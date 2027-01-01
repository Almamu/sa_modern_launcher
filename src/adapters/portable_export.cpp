#include "transfer.hpp"
#include "platform/root.hpp"
namespace sa {
void exportPortable(const StoragePaths &from, QString destination, QString payload,
                    const QList<SavedPackage> &packages, const std::atomic_bool &stop) {
    auto id = directoryIdentity(destination);
    if (from.mode != StorageMode::Installed || id.isEmpty() || !QDir(destination).isEmpty())
        throw Failure{Phase::Protected};
    auto prefs = loadPreferences(from);
    for (auto path :
         {from.home, from.runtime, from.archives, from.preferences, payload, q(prefs.source)})
        if (!path.isEmpty() && (path == destination || destination.startsWith(path + "/")))
            throw Failure{Phase::Unsafe};
#ifndef SA_PAYLOAD_DIGEST
    throw Failure{Phase::Integrity, "Missing standalone distribution"};
#else
    if (hashFile(payload + "/payload.json") != QStringLiteral(SA_PAYLOAD_DIGEST))
        throw Failure{Phase::Integrity};
#endif
    auto manifest = readJson(payload + "/payload.json");
    if (manifest.isEmpty() || directoryIdentity(payload).isEmpty())
        throw Failure{Phase::Integrity};
    auto parent = QFileInfo(destination).absolutePath();
    requireSpace(transferSize(from, packages, payload), QStorageInfo(parent).bytesAvailable());
    QTemporaryDir stage(parent + "/.export-XXXXXX");
    if (!stage.isValid())
        throw Failure{Phase::Permission};
    auto target = resolveStorage(Distribution::Portable, stage.path(), {}, {}, {});
    transferManaged(from, target, packages, stop);
    for (auto path : manifest.keys()) {
        if (!safeName(path))
            throw Failure{Phase::Unsafe};
        if (manifest.value(path).toString().startsWith("link:"))
            continue;
        copyVerified(payload + "/" + path, stage.filePath(path), manifest.value(path).toString(),
                     stop);
    }
#ifdef Q_OS_MACOS
    for (auto path : manifest.keys()) {
        auto value = manifest.value(path).toString();
        if (!value.startsWith("link:"))
            continue;
        auto target = value.mid(5);
        if (!safeName(target) || !QFile::link(target, stage.filePath(path)))
            throw Failure{Phase::Integrity};
    }
#endif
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
} // namespace sa
