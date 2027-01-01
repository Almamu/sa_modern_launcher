#include "transfer.hpp"
#include "platform/root.hpp"
namespace sa {
void copyVerified(QString source, QString destination, QString digest,
                  const std::atomic_bool &stop) {
    if (stop)
        throw Failure{Phase::Interrupted};
    if (!directPath(QFileInfo(source)) || !QFileInfo(source).isFile() || digest.size() != 64 ||
        QFileInfo(destination).isSymLink())
        throw Failure{Phase::Unsafe};
    if (QFileInfo::exists(destination)) {
        if (directPath(QFileInfo(destination)) && hashFile(destination) == digest)
            return;
        throw Failure{Phase::Protected};
    }
    auto dir = QFileInfo(destination).absolutePath();
    if (!QDir().mkpath(dir) || directoryIdentity(dir).isEmpty())
        throw Failure{Phase::Permission};
    QFile in(source);
    // QTemporaryFile keeps a native handle open after close() on Windows.
    // Use a unique exclusive file so the guarded rename can acquire delete access.
    const auto path = dir + "/.incoming-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
    QFile temp;
    if (!in.open(QFile::ReadOnly))
        throw Failure{Phase::Permission};
    createOutput(temp, dir, path);
    auto cleanup = qScopeGuard([&] {
        temp.close();
        QFile::remove(path);
    });
    while (!in.atEnd()) {
        if (stop)
            throw Failure{Phase::Interrupted};
        auto bytes = in.read(1024 * 1024);
        if (bytes.isEmpty() || temp.write(bytes) != bytes.size())
            throw Failure{Phase::Space};
    }
    finishOutput(temp, QFileInfo(source).isExecutable());
    temp.close();
    if (hashFile(path) != digest || hashFile(source) != digest)
        throw Failure{Phase::Integrity};
    safeMove(dir, path, destination);
    cleanup.dismiss();
}
void publishTree(QString source, QString destination, const FileSet &files,
                 const std::atomic_bool &stop, std::function<void(QString)> finalize) {
    auto id = directoryIdentity(destination);
    if (id.isEmpty() || directoryIdentity(source).isEmpty() || destination == source ||
        destination.startsWith(source + "/") || !QDir(destination).isEmpty())
        throw Failure{Phase::Protected};
    auto parent = QFileInfo(destination).absolutePath();
    QTemporaryDir stage(parent + "/.portable-XXXXXX");
    if (!stage.isValid())
        throw Failure{Phase::Permission};
    for (auto i = files.cbegin(); i != files.cend(); ++i) {
        if (!safeName(i.key()))
            throw Failure{Phase::Unsafe};
        copyVerified(source + "/" + i.key(), stage.filePath(i.key()), i.value(), stop);
    }
    if (finalize)
        finalize(stage.path());
    if (stop)
        throw Failure{Phase::Interrupted};
    if (directoryIdentity(destination) != id || !QDir().rmdir(destination))
        throw Failure{Phase::Protected};
    try {
        safeMove(parent, stage.path(), destination);
    } catch (...) {
        QDir().mkdir(destination);
        throw;
    }
    stage.setAutoRemove(false);
}
static QJsonObject checkedReceipt(const StoragePaths &from, const QList<SavedPackage> &packages,
                                  const std::atomic_bool &stop) {
    auto receipt = readJson(from.runtime + "/.sa_modern_launcher/receipt.json");
    if (receipt.isEmpty() && !QFileInfo::exists(from.runtime))
        return {};
    for (const auto &p : packages) {
        if (receipt["archive"] != p.digest || receipt["asset"] != q(p.release.asset) ||
            receipt["files"].toObject() != p.inventory)
            continue;
        if (!inspect(from.runtime, stop, p.inventory, q(p.release.tag)).game.playable())
            throw Failure{Phase::Integrity};
        return {{"schema", 2},
                {"tag", q(p.release.tag)},
                {"platform", q(p.release.platform)},
                {"asset", q(p.release.asset)},
                {"archive", p.digest},
                {"files", p.inventory}};
    }
    throw Failure{Phase::Integrity};
}
quint64 transferSize(const StoragePaths &from, const QList<SavedPackage> &packages,
                     QString payload) {
    quint64 size = 1024 * 1024;
    for (const auto &p : packages)
        size += QFileInfo(p.path).size() + p.sums.size() + 4096;
    auto files = readJson(from.runtime + "/.sa_modern_launcher/receipt.json")["files"].toObject();
    for (const auto &file : files)
        size += file.toObject()["size"].toInteger();
    if (!payload.isEmpty()) {
        auto manifest = readJson(payload + "/payload.json");
        for (auto path : manifest.keys())
            size += QFileInfo(payload + "/" + path).size();
    }
    return size;
}
void transferManaged(const StoragePaths &from, const StoragePaths &to,
                     const QList<SavedPackage> &packages, const std::atomic_bool &stop,
                     std::function<void(int)> progress) {
    if (stop)
        throw Failure{Phase::Interrupted};
    QStringList roots;
    for (const auto &path : {from.runtime, from.archives, to.runtime, to.archives})
        if (QFileInfo::exists(path))
            roots << path;
    RootLocks locks(roots);
    const auto receipt = checkedReceipt(from, packages, stop);
    auto inventory = receipt["files"].toObject();
    for (auto folder : QDir(from.archives).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        if (folder.fileName().startsWith("damaged-"))
            continue;
        if (std::none_of(packages.begin(), packages.end(), [&](const auto &p) {
                return QFileInfo(p.path).absolutePath() == folder.absoluteFilePath();
            }))
            throw Failure{Phase::Integrity, folder.fileName().toStdString()};
    }
    if (!QDir().mkpath(to.archives) || directoryIdentity(to.archives).isEmpty())
        throw Failure{Phase::Permission};
    requireSpace(transferSize(from, packages), QStorageInfo(to.archives).bytesAvailable());
    int completed = 0;
    for (const auto &p : packages) {
        if (stop)
            throw Failure{Phase::Interrupted};
        auto dir = to.archives + "/" + p.digest + "-" + q(p.release.asset);
        if (QFileInfo::exists(dir)) {
            if (readPackage(dir).digest != p.digest)
                throw Failure{Phase::Protected};
        } else {
            QTemporaryDir stage(to.archives + "/.incoming-XXXXXX");
            if (!stage.isValid())
                throw Failure{Phase::Permission};
            writePackage(p, stage.path());
            safeMove(to.archives, stage.path(), dir);
            stage.setAutoRemove(false);
        }
        if (progress)
            progress(++completed);
    }
    if (QFileInfo::exists(to.runtime) && !QDir(to.runtime).isEmpty()) {
        if (receipt.isEmpty() ||
            readJson(to.runtime + "/.sa_modern_launcher/receipt.json") != receipt ||
            !inspect(to.runtime, stop, inventory, receipt["tag"].toString()).game.playable())
            throw Failure{Phase::Protected, to.runtime.toStdString()};
        return;
    }
    if (receipt.isEmpty())
        return;
    if (!QDir().mkpath(to.runtime) || directoryIdentity(to.runtime).isEmpty())
        throw Failure{Phase::Permission};
    FileSet files;
    for (auto path : inventory.keys()) {
        if (inventory.value(path).toObject()["link"].toBool())
            continue;
        files[path] = inventory.value(path).toObject()["digest"].toString();
    }
    publishTree(from.runtime, to.runtime, files, stop, [&](QString staged) {
#ifdef Q_OS_MACOS
        if (inventory.contains(bundleLink))
            createBundleLink(staged, staged + "/" + bundleLink);
#endif
        Store store(staged);
        store.prepare();
        store.recover();
        saveJson(store.base + "/receipt.json", receipt);
        if (!inspect(staged, stop, inventory, receipt["tag"].toString()).game.playable())
            throw Failure{Phase::Integrity};
    });
}
} // namespace sa
namespace sa {
TransferResult exportArchives(const QList<SavedPackage> &items, QString root,
                              const std::atomic_bool &stop) {
    TransferResult result;
    if (directoryIdentity(root).isEmpty())
        throw Failure{Phase::Unsafe};
    Lock lock(root);
    for (const auto &p : items) {
        if (stop)
            break;
        try {
            auto dir = root + "/" + p.digest + "-" + q(p.release.asset);
            if (QFileInfo::exists(dir)) {
                auto previous = readPackage(dir);
                if (previous.digest != p.digest || previous.release.asset != p.release.asset)
                    throw Failure{Phase::Integrity};
                ++result.skipped;
                continue;
            }
            QTemporaryDir stage(root + "/.outgoing-XXXXXX");
            if (!stage.isValid())
                throw Failure{Phase::Permission};
            writePackage(p, stage.path());
            if (stop)
                break;
            safeMove(root, stage.path(), dir);
            stage.setAutoRemove(false);
            ++result.added;
        } catch (const Failure &) {
            ++result.rejected;
        }
    }
    return result;
}
bool importArchive(Library &target, SavedPackage p, QString proof) {
    if (proof.size() != 64 || proof.toLower() != p.digest || !version(p.release.tag) ||
        q(p.release.asset) != assetName(q(p.release.tag), q(p.release.platform)))
        throw Failure{Phase::Integrity};
    // Transferred GitHub IDs are descriptive and cannot direct a retrieval.
    auto before = target.find(p.release);
    target.retain(p.release, p.path, p.sums, p.digest);
    return before.path.isEmpty();
}
} // namespace sa
