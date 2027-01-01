#include "platform/root.hpp"
#include "platform/trust.hpp"
#include "inspect.hpp"
#include "core/validation/installation.hpp"
#ifdef Q_OS_MACOS
#include <unistd.h>
#endif
namespace sa {
bool directPath(const QFileInfo &info) {
    const auto canonical = info.canonicalFilePath();
    auto path = info.absoluteFilePath();
    if (canonical == path)
        return true;
#ifdef Q_OS_MACOS
    // APFS can return the stored spelling of a case-insensitive lookup.
    // Allow that spelling only when every component is a direct entry.
    if (canonical.compare(path, Qt::CaseInsensitive) != 0)
        return false;
    while (path != "/") {
        QFileInfo component(path);
        if (component.isSymLink())
            return false;
        path = component.absolutePath();
    }
    return true;
#else
    return false;
#endif
}
QString digestAt(QString root, QString relative) {
    QFileInfo f(root + "/" + relative);
    if (!safeName(relative) || !f.isFile())
        return {};
#ifdef Q_OS_MACOS
    if (relative == bundleLink && f.isSymLink()) {
        char target[256];
        auto length =
            readlink(QFile::encodeName(f.absoluteFilePath()).constData(), target, sizeof target);
        if (length <= 0 || QByteArrayView(target, length) != QByteArrayView(linkTarget))
            return {};
        QFileInfo sibling(f.absolutePath() + "/" + linkTarget);
        if (!directPath(sibling) || sibling.isSymLink() || !sibling.isFile())
            return {};
        return QCryptographicHash::hash(linkTarget, QCryptographicHash::Sha256).toHex();
    }
#endif
    if (f.isSymLink() || !directPath(f))
        return {};
    return hashFile(f.absoluteFilePath());
}
// Unknown builds can be offered for explicit play only on a compatible host.
static bool nativeHeader(QString path) {
    QFile f(path);
    if (!f.open(QFile::ReadOnly))
        return false;
    auto bytes = f.read(64);
    if (bytes.size() != 64)
        return false;
#ifdef Q_OS_LINUX
    if (bytes.left(4) != QByteArray::fromHex("7f454c46") || bytes[5] != 1)
        return false;
    auto machine = qFromLittleEndian<quint16>(bytes.constData() + 18);
    return (platform() == "linux-x86-64" && machine == 62) ||
           (platform() == "linux-aarch64" && machine == 183) ||
           (platform() == "linux-i386" && machine == 3);
#elif defined(Q_OS_WIN)
    if (bytes.left(2) != "MZ" || !f.seek(qFromLittleEndian<quint32>(bytes.constData() + 60)))
        return false;
    auto header = f.read(6);
    if (header.size() != 6 || header.left(4) != QByteArray("PE\0\0", 4))
        return false;
    auto machine = qFromLittleEndian<quint16>(header.constData() + 4);
    return machine == 0x14c || (machine == 0x8664 && platform() == "windows-x64");
#else
    auto magic = qFromBigEndian<quint32>(bytes.constData());
    if (magic == 0xcafebabe || magic == 0xcafebabf)
        return true;
    return magic == 0xcffaedfe &&
           qFromLittleEndian<quint32>(bytes.constData() + 4) ==
               (QSysInfo::currentCpuArchitecture() == "arm64" ? 0x0100000cu : 0x01000007u);
#endif
}
bool matchesInstalled(const QString &root, const QString &path, const QJsonObject &expected) {
    QFileInfo file(root + "/" + path);
    bool link = expected["link"].toBool();
    if (link != file.isSymLink() || (link && path != bundleLink))
        return false;
    // The ZIP reader records zero bytes for the alias. QFileInfo::size follows it.
    auto size = link ? 0 : file.size();
    return size == expected["size"].toInteger(-1) &&
           matches(
               {expected["digest"].toString().toStdString(), quint64(expected["size"].toInteger())},
               size, digestAt(root, path).toStdString());
}
BaseSource inspectSource(QString root, const std::atomic_bool &stop, QJsonObject pc,
                         QJsonObject disc) {
    BaseSource source{root.toStdString(), directoryIdentity(root).toStdString(), "pc-1.0-us"};
    if (source.identity.empty())
        throw Failure{Phase::Invalid, source.path};
    if (pc.isEmpty()) {
        pc = readJson(":/catalog/pc/1.0-us.json");
        disc = readJson(":/catalog/ps2/sles-52541-1.03.json");
    }
    if (pc.isEmpty())
        throw Failure{Phase::Invalid, "catalog"};
    MapEvidence map;
    for (auto key : pc.keys()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        auto record = pc.value(key).toObject();
        if (!record["required"].toBool())
            continue;
        auto path = record["destination"].toString();
        auto alternative = disc.value(key).toObject();
        auto group = alternative["group"].toString().toStdString();
        QStringList variants{path, key};
        variants << key.left(key.lastIndexOf('/') + 1) + path.section('/', -1);
        if (!alternative.isEmpty()) {
            auto upper = alternative["source"].toString();
            variants << upper;
            if (key.startsWith("data/maps/"))
                variants << "data/maps/" + upper.mid(10)
                         << path.left(path.lastIndexOf('/') + 1) + upper.section('/', -1);
        }
        variants.removeDuplicates();
        AssetStatus status = AssetStatus::Missing;
        for (const auto &candidate : variants) {
            if (!safeName(candidate))
                continue;
            QFileInfo info(root + "/" + candidate);
            if (!info.isFile() || !info.isReadable() || info.isSymLink() || !directPath(info) ||
                info.size() <= 0)
                continue;
            auto hash = digestAt(root, candidate);
            if (hash.isEmpty())
                continue;
            const auto exact = [&](const QJsonObject &r) {
                return r["size"].toInteger() == info.size() && r["digest"] == hash;
            };
            status = assetStatus(true, info.size(), exact(record), exact(alternative));
            path = candidate;
            break;
        }
        if (status == AssetStatus::Missing || (group == "map" && !map.observe(status)))
            throw Failure{Phase::Invalid, path.toStdString()};
        source.assets.push_back({path.toStdString(), group, status});
    }
    if (!eligible(source))
        throw Failure{Phase::Invalid, source.path};
    return source;
}
Inspection inspect(QString root, const std::atomic_bool &stop, QJsonObject target, QString tag) {
    Inspection result;
    auto &g = result.game;
    const auto exe = executable();
    g.executable = exe.toStdString();
    g.platform = platform().toStdString();
    auto fail = [&](QString path, Phase reason = Phase::Invalid) {
        g.blocker = reason;
        g.problem = path.toStdString();
        return result;
    };
    if (target.isEmpty()) {
        auto receipt = readJson(root + "/.sa_modern_launcher/receipt.json");
        tag = receipt["tag"].toString();
        auto arch = receipt["platform"].toString();
        auto digest = receipt["archive"].toString();
        target = receipt["files"].toObject();
        auto id = assetName(tag, arch);
        if (!version(tag.toStdString()) ||
            !nativeEvidence().matchesInventory(id, digest, inventoryProof(id, digest, target)))
            return fail("receipt", Phase::Integrity);
        g.platform = arch.toStdString();
    }
    if (!target.contains(exe) || !version(tag.toStdString()))
        return fail(exe, Phase::Integrity);
    result.inventory = target;
    g.tag = tag.toStdString();
    for (const auto &path : target.keys()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        if (!safeName(path))
            return fail(path, Phase::Unsafe);
        const auto item = target.value(path).toObject();
        QFileInfo file(root + "/" + path);
        if (!file.exists() && !file.isSymLink()) {
            result.missing << path;
            continue;
        }
        if (!matchesInstalled(root, path, item))
            return fail(path, Phase::Protected);
#ifndef Q_OS_WIN
        if (!file.isSymLink() && item["exec"].toBool() != file.isExecutable())
            return fail(path, Phase::Conflict);
#endif
        result.owned[path] = item["digest"].toString();
    }
    if (!result.missing.isEmpty())
        return fail(result.missing.first());
    if (!nativeHeader(root + "/" + exe) || !QFileInfo(root + "/" + exe).isExecutable())
        return fail(exe);
    QDirIterator entries(root, QDir::Files | QDir::Hidden | QDir::System,
                         QDirIterator::Subdirectories);
    while (entries.hasNext()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        auto path = QDir(root).relativeFilePath(entries.next());
        if (path.startsWith(".sa_modern_launcher/") || target.contains(path))
            continue;
        if (entries.fileInfo().isSymLink() || entries.fileInfo().isExecutable() ||
            QStringList{"asi", "dll", "so", "dylib", "exe"}.contains(
                entries.fileInfo().suffix().toLower()))
            return fail(path, Phase::Conflict);
    }
    g.fingerprint = result.owned.value(exe).toStdString();
    return result;
}
} // namespace sa
