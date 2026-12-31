#include "inspect.hpp"
#include "core/validation/installation.hpp"
#ifdef Q_OS_MACOS
#include <unistd.h>
#endif
namespace sa {
QJsonObject profile(QString tag, QString arch) {
    return readJson(":/catalog/releases/" + tag + ".json").value(arch).toObject();
}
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
Inspection inspect(QString root, const std::atomic_bool &stop, QJsonObject target, QString tag) {
    Inspection result;
    auto &g = result.game;
    auto exe = executable();
    auto arch = platform();
    g.executable = exe.toStdString();
    auto fail = [&](QString path, Phase reason = Phase::Invalid) {
        g.blocker = reason;
        g.problem = path.toStdString();
        return result;
    };
    auto fingerprint = digestAt(root, exe);
    if (!nativeHeader(root + "/" + exe) || fingerprint.isEmpty() ||
        !QFileInfo(root + "/" + exe).isExecutable())
        return fail(exe);
    g.fingerprint = fingerprint.toStdString();
    auto pc = readJson(":/catalog/pc/1.0-us.json"),
         disc = readJson(":/catalog/ps2/sles-52541-1.03.json");
    if (pc.isEmpty() || disc.isEmpty())
        return fail("catalog");
    QStringList hosts{arch};
#ifdef Q_OS_WIN
    if (arch == "windows-x64")
        hosts << "windows-x86";
#elif defined(Q_OS_MACOS)
    if (QSysInfo::currentCpuArchitecture() == "arm64")
        hosts << "macos-arm64";
#endif
    for (auto file : QDir(":/catalog/releases").entryList({"*.json"}, QDir::Files)) {
        for (auto h : hosts) {
            auto candidate = profile(file.chopped(5), h)["files"].toObject();
            if (candidate.value(exe).toObject()["digest"] == fingerprint) {
                target = candidate;
                tag = file.chopped(5);
                arch = h;
            }
        }
    }
    g.platform = arch.toStdString();
    g.tag = tag.toStdString();
    bool trusted =
        !tag.isEmpty() && trustedInventory(profile(tag, arch)["files"].toObject(), target);
    auto known = target.isEmpty() ? profile("v0.5.0", arch)["files"].toObject() : QJsonObject{};
    if (target.isEmpty()) {
        for (auto path : known.keys()) {
            if (!known.value(path).toObject()["required"].toBool() || path == exe)
                continue;
            if (!QFileInfo(root + "/" + path).isFile())
                return fail(path);
        }
        // An unrecognized binary never grants write authority.
        if (pc.value(exe).toObject()["digest"] == fingerprint)
            return fail(exe);
        for (auto p : {"data/script/main.scm", "data/script/script.img", "text/american.gxt",
                       "models/padbtns.txd"}) {
            if (digestAt(root, p).isEmpty())
                return fail(p);
        }
    }
    result.inventory = target;
    auto ps2 = disc.value("models/gta3.img").toObject();
    bool map = QFileInfo(root + "/models/gta3.img").size() == ps2["size"].toInteger();
    QMap<QString, QString> overlay;
    for (auto path : target.keys())
        overlay[path.toLower()] = path;
    for (auto key : pc.keys()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        auto record = pc.value(key).toObject();
        auto path = record["destination"].toString();
        auto alternative = disc.value(key).toObject();
        if (!alternative.isEmpty()) {
            auto group = alternative["group"].toString().toStdString();
            auto upper = alternative["source"].toString();
            QStringList variants{path, key, upper};
            if (key.startsWith("data/maps/"))
                variants << "data/maps/" + upper.mid(10)
                         << path.left(path.lastIndexOf('/') + 1) + upper.section('/', -1);
            bool found = false;
            if (group == "independent" || map) {
                for (auto variant : variants)
                    if (matchesInstalled(root, variant, alternative)) {
                        found = true;
                        break;
                    }
            }
            if (useDisc(group, map, found)) {
                result.protectedPaths.insert(key);
                continue;
            }
            if (map && group == "map")
                return fail(path);
        }
        if (overlay.contains(key) || !record["required"].toBool())
            continue;
        if (known.contains(path))
            continue;
        if (!matchesInstalled(root, path, record))
            return fail(path);
        if (record["policy"] == "copy")
            result.owned[path] = record["digest"].toString();
    }
    for (auto path : target.keys()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        if (result.protectedPaths.contains(path.toLower()))
            continue;
        auto item = target.value(path).toObject();
        if (!matchesInstalled(root, path, item)) {
            if (item["required"].toBool())
                return fail(path);
            continue;
        }
        if (trusted)
            result.owned[path] = item["digest"].toString();
    }
    return result;
}
} // namespace sa
