#include "library.hpp"
#include "platform/root.hpp"
namespace sa {
static constexpr auto repo = "Almamu/sa_modern";
static void validate(const SavedPackage &p, bool hashBytes = true) {
    auto &r = p.release;
    if (!version(r.tag) || !safeName(q(r.asset)) ||
        !QStringList{"windows-x64", "windows-x86", "macos-arm64", "macos-universal", "linux-x86-64",
                     "linux-i386", "linux-aarch64"}
             .contains(q(r.platform)) ||
        q(r.asset) != assetName(q(r.tag), q(r.platform)) ||
        expectedDigest(p.sums, q(r.asset)) != p.digest ||
        (!r.digest.empty() && q(r.digest) != "sha256:" + p.digest) || !QFileInfo(p.path).isFile() ||
        !directPath(QFileInfo(p.path)) || (r.size && quint64(QFileInfo(p.path).size()) != r.size) ||
        (hashBytes && hashFile(p.path) != p.digest))
        throw Failure{Phase::Integrity, r.asset};
}
static SavedPackage readManifest(QString directory) {
    if (directoryIdentity(directory).isEmpty())
        throw Failure{Phase::Unsafe};
    auto path = directory + "/manifest.json";
    QFile sums(directory + "/SHA256SUMS");
    if (!directPath(QFileInfo(path)) || !directPath(QFileInfo(sums)) ||
        !sums.open(QFile::ReadOnly) || sums.size() > 2 * 1024 * 1024)
        throw Failure{Phase::Integrity};
    auto m = readJson(path);
    if (m["schema"] != 1 || m["repository"] != repo || m["length"].toInteger() <= 0)
        throw Failure{Phase::Integrity};
    auto str = [&](QString key) { return m.value(key).toString().toStdString(); };
    Release r{str("tag"),
              str("asset"),
              str("digest"),
              m["releaseId"].toVariant().toULongLong(),
              m["assetId"].toVariant().toULongLong(),
              quint64(m["length"].toInteger()),
              0,
              str("platform")};
    SavedPackage p{r, directory + "/" + q(r.asset), m["sha256"].toString(), sums.readAll()};
    validate(p, false);
    p.release.digest = "sha256:" + p.digest.toStdString();
    return p;
}
SavedPackage readPackage(QString directory) {
    auto p = readManifest(directory);
    if (hashFile(p.path) != p.digest)
        throw Failure{Phase::Integrity};
    return p;
}
void writePackage(const SavedPackage &p, QString directory) {
    const auto &r = p.release;
    validate(p);
    if (directoryIdentity(directory).isEmpty() || !QDir(directory).isEmpty() ||
        !QFile::copy(p.path, directory + "/" + q(r.asset)))
        throw Failure{Phase::Protected};
    QFile sums(directory + "/SHA256SUMS");
    if (!sums.open(QFile::WriteOnly | QFile::NewOnly) || sums.write(p.sums) != p.sums.size())
        throw Failure{Phase::Space};
    sums.close();
    saveJson(directory + "/manifest.json", {{"schema", 1},
                                            {"repository", repo},
                                            {"tag", q(r.tag)},
                                            {"asset", q(r.asset)},
                                            {"platform", q(r.platform)},
                                            {"digest", q(r.digest)},
                                            {"sha256", p.digest},
                                            {"releaseId", QString::number(r.id)},
                                            {"assetId", QString::number(r.assetId)},
                                            {"length", QFileInfo(p.path).size()}});
    for (auto leaf : QStringList{q(r.asset), "manifest.json", "SHA256SUMS"})
        syncPath(directory + "/" + leaf);
    syncPath(directory);
    if (readPackage(directory).digest != p.digest)
        throw Failure{Phase::Integrity};
}
bool Library::trusts(QString name, QString hash, const QJsonObject &files) const {
    auto proof = inventoryProof(name, hash, files);
    if (proof.isEmpty())
        return false;
    {
        QMutexLocker lock(&session->mutex);
        if (session->entries.value(revisionKey(name, hash)) == proof)
            return true;
    }
    return evidence.matchesInventory(name, hash, proof);
}
SavedPackage Library::retain(Release r, QString file, QByteArray sums, QString digest) {
    SavedPackage p{r, file, digest, sums};
    validate(p);
    if (!QDir().mkpath(root) || directoryIdentity(root).isEmpty())
        throw Failure{Phase::Permission};
    Lock lock(root);
    const auto name = q(r.asset);
    p.inventory = unpack(file, name, {}, nullptr, {}, digest);
    auto proof = inventoryProof(name, digest, p.inventory);
    if (proof.isEmpty())
        throw Failure{Phase::Integrity};
    const auto key = revisionKey(name, digest);
    const auto previous = evidence.read(key);
    if (!previous.isEmpty() && previous != proof)
        throw Failure{Phase::Integrity};
    p.release.digest = "sha256:" + digest.toStdString();
    auto folder = root + "/" + digest + "-" + name;
    // A retry always validates the caller's independent input again. Never follow
    // paths from a journal carried in a shared library.
    const auto journal = root + "/.replacing-" + digest + ".json";
    const QJsonObject intent{{"schema", 1}, {"asset", name}, {"sha256", digest}};
    auto interrupted = QFileInfo::exists(journal);
    if (QFileInfo(journal).isSymLink() || (interrupted && readJson(journal) != intent))
        throw Failure{Phase::Protected};
    bool publish = true;
    if (QFileInfo::exists(folder)) {
        if (directoryIdentity(folder).isEmpty())
            throw Failure{Phase::Unsafe};
        try {
            auto existing = readPackage(folder);
            publish = false;
            if (existing.digest != digest || existing.release.asset != r.asset)
                throw Failure{Phase::Protected};
        } catch (Failure e) {
            if (e.phase != Phase::Integrity || !trusts(name, digest, p.inventory))
                throw;
        }
    }
    if (publish) {
        requireSpace(QFileInfo(file).size() + sums.size() + 4096,
                     QStorageInfo(root).bytesAvailable());
        QTemporaryDir stage(root + "/.incoming-XXXXXX");
        if (!stage.isValid())
            throw Failure{Phase::Permission};
        writePackage(p, stage.path());
        auto damaged = root + "/damaged-" + QUuid::createUuid().toString(QUuid::WithoutBraces);
        bool replacing = QFileInfo::exists(folder);
        if (replacing) {
            saveJson(journal, intent);
            syncPath(journal);
            syncPath(root);
            interrupted = true;
            safeMove(root, folder, damaged);
        }
        try {
            safeMove(root, stage.path(), folder);
        } catch (...) {
            if (replacing)
                safeMove(root, damaged, folder);
            throw;
        }
        stage.setAutoRemove(false);
        syncPath(root);
    }
    if (interrupted) {
        if (readPackage(folder).digest != digest || readJson(journal) != intent ||
            !QFile::remove(journal))
            throw Failure{Phase::RecoveryFailed};
        syncPath(root);
    }
    p.path = folder + "/" + name;
    {
        QMutexLocker guard(&session->mutex);
        session->entries[key] = proof;
    }
    evidence.remember(key, proof);
    return p;
}
static void checkStop(const std::atomic_bool *stop) {
    if (stop && *stop)
        throw Failure{Phase::Interrupted};
}
QList<Release> Library::pending(const std::atomic_bool *stop) const {
    QList<Release> result;
    checkStop(stop);
    if (directoryIdentity(root).isEmpty())
        return result;
    QDirIterator entries(root, QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    while (entries.hasNext()) {
        checkStop(stop);
        auto folder = entries.next();
        if (entries.fileName().startsWith("damaged-"))
            continue;
        try {
            auto p = readManifest(folder);
            if (entries.fileName() == p.digest + "-" + q(p.release.asset))
                result.append(p.release);
        } catch (const Failure &) {
            // A malformed local entry must not hide independent, valid releases.
        }
    }
    return result;
}
SavedPackage Library::verify(QString directory, const std::atomic_bool *stop) const {
    checkStop(stop);
    try {
        auto p = readManifest(directory);
        const auto name = q(p.release.asset);
        if (QFileInfo(directory).fileName() != p.digest + "-" + name)
            return {};
        // unpack rehashes the same open file before enumerating, with cancellation.
        p.inventory = unpack(p.path, name, {}, stop, {}, p.digest);
        if (trusts(name, p.digest, p.inventory))
            return p;
    } catch (const Failure &error) {
        if (error.phase == Phase::Interrupted)
            throw;
    }
    return {};
}
QList<SavedPackage> Library::verified(const std::atomic_bool *stop,
                                      std::function<void(const SavedPackage &)> onVerified,
                                      QString priorityTag) const {
    QList<SavedPackage> result;
    checkStop(stop);
    if (directoryIdentity(root).isEmpty())
        return result;
    auto folders = QDir(root).entryList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
    if (!priorityTag.isEmpty()) {
        const QString prefix = "-gtasa-pc-" + priorityTag + "-";
        std::stable_partition(folders.begin(), folders.end(), [&](const QString &folder) {
            return folder.mid(64).startsWith(prefix);
        });
    }
    for (const auto &folder : folders) {
        checkStop(stop);
        if (folder.startsWith("damaged-"))
            continue;
        auto p = verify(root + "/" + folder, stop);
        checkStop(stop);
        if (p.path.isEmpty())
            continue;
        if (onVerified)
            onVerified(p);
        result << p;
    }
    checkStop(stop);
    return result;
}
SavedPackage Library::find(const Release &r, const std::atomic_bool *stop) const {
    checkStop(stop);
    const QString name = q(r.asset);
    if (directoryIdentity(root).isEmpty() || !version(r.tag) || !safeName(name))
        return {};
    QStringList folders;
    if (!r.digest.empty()) {
        const QString digest = q(r.digest);
        if (!QRegularExpression("^sha256:[0-9a-f]{64}$").match(digest).hasMatch())
            throw Failure{Phase::Integrity, r.asset};
        folders << digest.mid(7) + "-" + name;
    } else {
        // Legacy imports may lack an advertised digest. Never guess between revisions.
        folders = QDir(root).entryList({"*-" + name}, QDir::Dirs | QDir::NoSymLinks);
    }
    SavedPackage match;
    for (auto folder : folders) {
        auto p = verify(root + "/" + folder, stop);
        checkStop(stop);
        if (p.path.isEmpty() || p.release.asset != r.asset || p.release.tag != r.tag ||
            (!r.platform.empty() && p.release.platform != r.platform))
            continue;
        if (r.size && r.size != p.release.size)
            throw Failure{Phase::Integrity};
        if (!match.path.isEmpty())
            return {};
        match = std::move(p);
    }
    return match;
}
} // namespace sa
