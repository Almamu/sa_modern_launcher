#include "update.hpp"
namespace sa {
QString fingerprint(QString file) {
    QFileInfo info(file);
    if (info.isSymLink())
        throw Failure{Phase::Unsafe};
    if (!info.exists())
        return {};
    if (!directPath(info))
        throw Failure{Phase::Unsafe};
    if (info.isFile()) {
        auto h = hashFile(file);
        if (h.isEmpty())
            throw Failure{Phase::Permission};
        return h;
    }
    if (!info.isDir() || info.fileName() != "gtasa-pc.app")
        throw Failure{Phase::Protected, file.toStdString()};
    QMap<QString, QString> entries;
    QDirIterator it(file, QDir::Files | QDir::System | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        auto path = it.next();
        auto rel = QDir(info.absolutePath()).relativeFilePath(path);
        auto h = digestAt(info.absolutePath(), rel);
        if (h.isEmpty())
            throw Failure{Phase::Unsafe};
        entries[rel] = h;
    }
    QCryptographicHash hash(QCryptographicHash::Sha256);
    for (auto i = entries.begin(); i != entries.end(); ++i)
        hash.addData(i.key().toUtf8() + ":" + i.value().toUtf8() + "\n");
    return hash.result().toHex();
}
void Store::recover() {
    if (!pending())
        return;
    auto j = readJson(base + "/journal.json");
    auto phase = j["phase"].toString();
    if (j.contains("identity") && j["identity"] != rootIdentity)
        throw Failure{Phase::RecoveryFailed};
    if (j["root"] != root || QUuid(j["id"].toString()).isNull())
        throw Failure{Phase::RecoveryFailed};
    if (phase == "committed" || phase == "staging" || phase == "restored") {
        cleanup();
        return;
    }
    if (phase != "applying" || !j["files"].isObject())
        throw Failure{Phase::RecoveryFailed};
    auto files = j["files"].toObject();
    // Corroborate creates with the transaction receipt before removing anything live.
    const QString receipt = ".sa_modern_launcher/receipt.json";
    QJsonObject inventory;
    if (files.contains(receipt)) {
        auto expected = files.value(receipt).toObject()["new"].toString();
        auto path = stage + "/" + receipt;
        if (!QFileInfo::exists(path))
            path = root + "/" + receipt;
        if (expected.isEmpty() || fingerprint(path) != expected)
            throw Failure{Phase::RecoveryFailed};
        inventory = readJson(path)["files"].toObject();
    }
    for (auto path : files.keys()) {
        auto item = files.value(path).toObject();
        if (path != receipt && item["old"].toString().isEmpty() &&
            (!inventory.contains(path) ||
             inventory.value(path).toObject()["digest"] != item["new"]))
            throw Failure{Phase::RecoveryFailed};
    }
    auto paths = files.keys();
    std::reverse(paths.begin(), paths.end());
    for (auto path : paths) {
        if (!safeName(path) && path != ".sa_modern_launcher/receipt.json")
            throw Failure{Phase::RecoveryFailed};
        auto item = files.value(path).toObject();
        auto old = item["old"].toString(), fresh = item["new"].toString();
        auto live = root + "/" + path, bak = backup + "/" + path;
        auto now = fingerprint(live);
        if ((fresh.size() != 64 && !(fresh.isEmpty() && old.size() == 64)) ||
            (!old.isEmpty() && old.size() != 64))
            throw Failure{Phase::RecoveryFailed};
        if (item["backup"] != q(Transaction::backupPath(path.toStdString())) ||
            !item["old"].isString() || !item["new"].isString())
            throw Failure{Phase::RecoveryFailed};
        auto staged = fingerprint(stage + "/" + path);
        if (!staged.isEmpty() && staged != fresh)
            throw Failure{Phase::RecoveryFailed};
        if (now == old) {
            if (!fingerprint(bak).isEmpty())
                throw Failure{Phase::RecoveryFailed};
            continue;
        }
        if ((!now.isEmpty() && now != fresh) || fingerprint(bak) != old)
            throw Failure{Phase::RecoveryFailed};
        if (!now.isEmpty())
            safeMove(root, live, stage + "/" + path);
        if (!old.isEmpty())
            safeMove(root, bak, live);
        if (fingerprint(live) != old)
            throw Failure{Phase::RecoveryFailed};
    }
    j["phase"] = "restored";
    saveJson(base + "/journal.json", j);
    syncPath(base + "/journal.json");
    syncPath(base);
    cleanup();
}
} // namespace sa
