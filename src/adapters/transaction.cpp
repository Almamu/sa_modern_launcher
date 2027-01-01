#include "platform/root.hpp"
#include "update.hpp"
namespace sa {
Store::Store(QString path)
    : root(path), base(path + "/.sa_modern_launcher"), stage(base + "/stage"),
      backup(base + "/backup"), rootIdentity(directoryIdentity(root)) {}
static QJsonObject owner(QString) {
    return {{"app", "sa_modern_launcher"}, {"schema", 2}, {"root", "."}};
}
void Store::validate() const {
    if (rootIdentity.isEmpty() || directoryIdentity(root) != rootIdentity)
        throw Failure{Phase::RecoveryFailed};
    QFileInfo info(base);
    if (info.isSymLink() || info.isJunction() || info.canonicalFilePath() != base ||
        QFileInfo(base + "/owner.json").isSymLink() ||
        (readJson(base + "/owner.json") != owner(root) &&
         readJson(base + "/owner.json") !=
             QJsonObject{{"app", "sa_modern_launcher"}, {"schema", 1}, {"root", root}}))
        throw Failure{Phase::RecoveryFailed};
    for (auto file : QDir(base).entryInfoList(QDir::AllEntries | QDir::Hidden | QDir::System |
                                              QDir::NoDotAndDotDot)) {
        if (file.isSymLink() || !QStringList{"owner.json", "journal.json", "stage", "backup",
                                             "receipt.json", "download"}
                                     .contains(file.fileName()))
            throw Failure{Phase::RecoveryFailed};
    }
}
bool Store::pending() const {
    if (!QFileInfo::exists(base) && !QFileInfo(base).isSymLink())
        return false;
    validate();
    return QFileInfo::exists(base + "/journal.json") || QFileInfo::exists(stage) ||
           QFileInfo::exists(backup) || QFileInfo::exists(base + "/download");
}
static void persist(QString base, QJsonObject data) {
    saveJson(base + "/journal.json", data);
    syncPath(base + "/journal.json");
    syncPath(base);
}
void Store::prepare() {
    if (rootIdentity.isEmpty() || directoryIdentity(root) != rootIdentity)
        throw Failure{Phase::RecoveryFailed};
    if (!QFileInfo::exists(base)) {
        if (!QDir().mkdir(base))
            throw Failure{Phase::Permission};
        saveJson(base + "/owner.json", owner(root));
        syncPath(base + "/owner.json");
        syncPath(base);
        syncPath(root);
    }
    validate();
    if (pending())
        throw Failure{Phase::RecoveryFailed};
    persist(base, {{"phase", "staging"},
                   {"root", root},
                   {"identity", rootIdentity},
                   {"id", QUuid::createUuid().toString()}});
    if (!QDir().mkdir(stage) || !QDir().mkdir(backup))
        throw Failure{Phase::Permission};
}
void Store::begin(const Plan &plan) {
    validate();
    auto j = readJson(base + "/journal.json");
    if (j["phase"] != "staging")
        throw Failure{Phase::RecoveryFailed};
    QJsonObject files;
    for (auto it = plan.begin(); it != plan.end(); ++it) {
        if (!safeName(it.key()) && it.key() != ".sa_modern_launcher/receipt.json")
            throw Failure{Phase::Unsafe};
        files[it.key()] =
            QJsonObject{{"old", it->before},
                        {"new", it->after},
                        {"backup", q(Transaction::backupPath(it.key().toStdString()))},
                        {"step", "planned"}};
    }
    j["files"] = files;
    j["phase"] = "applying";
    persist(base, j);
}
void Store::move(QString path, bool save) {
    validate();
    auto j = readJson(base + "/journal.json");
    auto files = j["files"].toObject();
    auto entry = files.value(path).toObject();
    auto source = (save ? root : stage) + "/" + path;
    auto dest = (save ? backup : root) + "/" + path;
    if (j["phase"] != "applying" || entry.isEmpty() ||
        fingerprint(source) != entry[save ? "old" : "new"].toString())
        throw Failure{Phase::Protected, path.toStdString()};
    if (!QFileInfo(source).isDir())
        syncPath(source);
    safeMove(root, source, dest);
    entry["step"] = save ? "saved" : "installed";
    files[path] = entry;
    j["files"] = files;
    persist(base, j);
}
void Store::commit() {
    validate();
    auto j = readJson(base + "/journal.json");
    if (j["phase"] != "applying")
        throw Failure{Phase::RecoveryFailed};
    j["phase"] = "committed";
    persist(base, j);
    cleanup();
}
void Store::cleanup() {
    validate();
    // A changed backup may be the only remaining copy of user data.
    auto journal = readJson(base + "/journal.json");
    auto files = journal["files"].toObject();
    QDirIterator entries(backup, QDir::Files | QDir::Hidden | QDir::System,
                         QDirIterator::Subdirectories);
    QSet<QString> verified;
    while (entries.hasNext()) {
        auto rel = QDir(backup).relativeFilePath(entries.next());
        if (rel.startsWith("gtasa-pc.app/"))
            rel = "gtasa-pc.app";
        if (verified.contains(rel))
            continue;
        auto old = files.value(rel).toObject()["old"].toString();
        if (journal["phase"] != "committed" || old.isEmpty() ||
            fingerprint(backup + "/" + rel) != old)
            throw Failure{Phase::RecoveryFailed};
        verified.insert(rel);
    }
    for (auto path : {stage, backup})
        if (QFileInfo::exists(path) && !QDir(path).removeRecursively())
            throw Failure{Phase::Locked};
    if (QFileInfo::exists(base + "/download") && !QFile::remove(base + "/download"))
        throw Failure{Phase::Locked};
    if (!QFile::remove(base + "/journal.json"))
        throw Failure{Phase::Locked};
    syncPath(base);
}
} // namespace sa
