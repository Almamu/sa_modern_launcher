#include "notes.hpp"
#include "io.hpp"
#include "platform/root.hpp"

namespace sa {
namespace {
constexpr qint64 budget = 16 * 1024 * 1024;
constexpr qint64 maxEntry = 2 * 1024 * 1024 + 4096;
constexpr auto repository = "Almamu/sa_modern";
QMutex cacheMutex;

// Asset IDs are a provisional revision only when GitHub supplies no digest.
// Never fall back to another revision merely because the tag is the same.
QJsonObject identity(const Release &r) {
    auto revision = q(r.digest);
    if (revision.startsWith("sha256:"))
        revision.remove(0, 7);
    if (revision.isEmpty())
        revision = "asset-" + QString::number(r.assetId);
    return {{"repository", repository},
            {"id", QString::number(r.id)},
            {"tag", q(r.tag)},
            {"build", q(r.platform)},
            {"revision", revision}};
}

QString filename(const QString &root, const Release &r) {
    auto bytes = QJsonDocument(identity(r)).toJson(QJsonDocument::Compact);
    return root + "/" + QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex() +
           ".json";
}

std::shared_ptr<const Notes> load(const QString &path, const Release &r, bool touch) {
    QFileInfo info(path);
    if (!info.isFile() || info.isSymLink() || info.size() > maxEntry)
        return {};
    QFile file(path);
    // Windows requires write access for a modification-time touch. Never create
    // a missing entry when opening the cache for reading.
    if (!(touch && file.open(QIODevice::ReadWrite | QIODevice::ExistingOnly)) &&
        !file.open(QIODevice::ReadOnly))
        return {};
    auto obj = QJsonDocument::fromJson(file.read(maxEntry + 1)).object();
    if (obj["identity"].toObject() != identity(r) || !obj["body"].isString() ||
        !obj["published"].isString() || !obj["updated"].isString() || !obj["fetched"].isString())
        return {};
    if (touch)
        file.setFileTime(QDateTime::currentDateTimeUtc(), QFileDevice::FileModificationTime);
    return std::make_shared<const Notes>(
        Notes{obj["body"].toString().toStdString(), obj["published"].toString().toStdString(),
              obj["updated"].toString().toStdString(), NotesStatus::Cached});
}

void trim(const QString &root, const QString &keep) {
    qint64 used = 0;
    static const QRegularExpression name("^[0-9a-f]{64}\\.json$");
    // Drop oldest entries first. Never remove unrelated files or follow links.
    const auto files =
        QDir(root).entryInfoList(QDir::Files | QDir::NoSymLinks, QDir::Time | QDir::Reversed);
    for (const auto &f : files)
        if (name.match(f.fileName()).hasMatch())
            used += f.size();
    for (const auto &f : files) {
        if (used <= budget)
            break;
        if (f.filePath() != keep && name.match(f.fileName()).hasMatch() &&
            QFile::remove(f.filePath()))
            used -= f.size();
    }
}
} // namespace

NotesCache::NotesCache(QString cacheRoot) {
    if (QDir::isAbsolutePath(cacheRoot))
        root = QDir(cacheRoot).filePath("release-notes");
}

std::shared_ptr<const Notes> NotesCache::read(const Release &r) const {
    QMutexLocker lock(&cacheMutex);
    if (root.isEmpty() || !version(r.tag) || !r.id || directoryIdentity(root).isEmpty())
        return {};
    return load(filename(root, r), r, true);
}

void NotesCache::write(const Release &r, const Notes &n) const {
    if (root.isEmpty() || !version(r.tag) || !r.id ||
        (n.status != NotesStatus::Published && n.status != NotesStatus::Empty) ||
        n.body.size() > maxEntry)
        return;
    QMutexLocker lock(&cacheMutex);
    if (!QDir().mkpath(root) || directoryIdentity(root).isEmpty())
        return;
    auto path = filename(root, r);
    auto old = load(path, r, false);
    if (old) {
        auto updated = QDateTime::fromString(q(n.updated), Qt::ISODate);
        auto previous = QDateTime::fromString(q(old->updated), Qt::ISODate);
        if ((updated.isValid() && previous.isValid() && updated < previous) ||
            (old->updated == n.updated && old->body == n.body && old->published == n.published))
            return;
    }
    QJsonObject entry{{"identity", identity(r)},
                      {"body", q(n.body)},
                      {"published", q(n.published)},
                      {"updated", q(n.updated)},
                      {"fetched", QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs)}};
    auto data = QJsonDocument(entry).toJson(QJsonDocument::Compact);
    QSaveFile file(path);
    if (data.size() > maxEntry || QFileInfo(path).isSymLink() || !file.open(QIODevice::WriteOnly) ||
        file.write(data) != data.size() || !file.commit())
        return;
    trim(root, path);
}
} // namespace sa
