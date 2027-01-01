#include "io.hpp"
namespace sa {
QString assetName(QString tag, QString platform) {
    return "gtasa-pc-" + tag + "-" + platform +
           (platform.startsWith("linux-") ? ".tar.xz" : ".zip");
}
Release discover(QJsonObject m, QString platform) {
    Release r;
    auto tag = m["tag_name"].toString();
    if (!version(tag.toStdString()) || m["prerelease"].toBool(true) || m["draft"].toBool(true) ||
        m["id"].toInteger() <= 0 || !m["assets"].isArray())
        return {};
    r.id = m["id"].toInteger();
    r.tag = tag.toStdString();
    r.platform = platform.toStdString();
    for (auto v : m["assets"].toArray()) {
        auto a = v.toObject();
        if (a["name"] == "SHA256SUMS" && a["state"] == "uploaded" && a["id"].toInteger() > 0) {
            if (r.checksumsId) {
                r.checksumsId = 0;
                break;
            }
            r.checksumsId = a["id"].toInteger();
            continue;
        }
        if (a["name"].toString() != assetName(tag, platform) || a["state"] != "uploaded" ||
            a["id"].toInteger() <= 0)
            continue;
        if (r.assetId) {
            r.assetId = 0;
            break;
        }
        r.assetId = a["id"].toInteger();
        r.asset = a["name"].toString().toStdString();
        r.size = std::max<qint64>(0, a["size"].toInteger());
        r.digest = a["digest"].toString().toStdString();
    }
    return r;
}
Release discoverAppleSilicon(QJsonObject metadata) {
    auto universal = discover(metadata, "macos-universal");
    // A duplicated or otherwise invalid universal asset must fail verification.
    for (auto asset : metadata["assets"].toArray())
        if (asset.toObject()["name"] == assetName(q(universal.tag), "macos-universal"))
            return universal;
    return discover(metadata, "macos-arm64");
}
QString expectedDigest(QByteArray sums, QString name) {
    QString result;
    for (auto line : sums.split('\n')) {
        auto parts = line.simplified().split(' ');
        if (parts.size() != 2 || parts[1] != name.toUtf8())
            continue;
        if (!result.isEmpty() || !QRegularExpression("^[0-9a-f]{64}$").match(parts[0]).hasMatch())
            throw Failure{Phase::Integrity};
        result = parts[0];
    }
    if (result.isEmpty())
        throw Failure{Phase::Integrity};
    return result;
}
} // namespace sa
#include "network.hpp"
#include <QtNetwork>
namespace sa {
bool allowedUrl(const QUrl &u) {
    return u.isValid() && u.scheme() == "https" && u.port(443) == 443 && u.userInfo().isEmpty() &&
           QStringList{"github.com", "api.github.com", "release-assets.githubusercontent.com",
                       "objects.githubusercontent.com"}
               .contains(u.host());
}
static QByteArray fetchWithLink(QUrl url, const std::atomic_bool &stop, QDeadlineTimer deadline,
                                Sink sink) {
    QNetworkAccessManager net;
    QElapsedTimer clock;
    clock.start();
    qint64 lastByte = 0;
    net.setTransferTimeout(0);
    for (int hop = 0; hop <= 4; hop++) {
        if (!allowedUrl(url) || stop || deadline.hasExpired())
            throw Failure{Phase::Interrupted};
        QNetworkRequest req(url);
        req.setHeader(QNetworkRequest::UserAgentHeader, "sa_modern_launcher");
        req.setRawHeader("Accept", !url.path().contains("/releases/assets/")
                                       ? "application/vnd.github+json"
                                       : "application/octet-stream");
        req.setAttribute(QNetworkRequest::RedirectPolicyAttribute,
                         QNetworkRequest::ManualRedirectPolicy);
        auto reply = net.get(req);
        reply->setReadBufferSize(256 * 1024);
        QEventLoop loop;
        QTimer timer;
        std::exception_ptr failure;
        auto drain = [&] {
            auto data = reply->readAll();
            if (failure || data.isEmpty() ||
                reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() != 200)
                return;
            try {
                lastByte = clock.elapsed();
                sink(data, reply->header(QNetworkRequest::ContentLengthHeader).toLongLong());
            } catch (...) {
                failure = std::current_exception();
                loop.quit();
            }
        };
        QObject::connect(reply, &QIODevice::readyRead, &loop, drain);
        QObject::connect(reply, &QNetworkReply::finished, &loop, &QEventLoop::quit);
        QObject::connect(&timer, &QTimer::timeout, &loop, [&] {
            if (stop || deadline.hasExpired() || stalled(clock.elapsed(), lastByte))
                loop.quit();
        });
        timer.start(50);
        loop.exec();
        timer.stop();
        drain();
        if (!stop && !deadline.hasExpired() && stalled(clock.elapsed(), lastByte) &&
            !reply->isFinished())
            throw Failure{Phase::Stalled};
        if (failure)
            std::rethrow_exception(failure);
        if (stop || deadline.hasExpired() || reply->error() != QNetworkReply::NoError ||
            !reply->isFinished())
            throw Failure{Phase::Interrupted};
        auto redirect = reply->attribute(QNetworkRequest::RedirectionTargetAttribute);
        if (redirect.isValid()) {
            url = url.resolved(redirect.toUrl());
            continue;
        }
        if (reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt() == 200)
            return reply->rawHeader("Link");
        break;
    }
    throw Failure{Phase::Interrupted};
}
void fetch(QUrl url, const std::atomic_bool &stop, QDeadlineTimer deadline, Sink sink) {
    fetchWithLink(url, stop, deadline, std::move(sink));
}
static MetadataResponse metadataResponse(QString url, const std::atomic_bool &stop,
                                         QDeadlineTimer deadline) {
    MetadataResponse result;
    result.link = fetchWithLink(QUrl(url), stop, deadline, [&](QByteArray data, qint64) {
        if (result.body.size() + data.size() > 2 * 1024 * 1024)
            throw Failure{Phase::Integrity};
        result.body += data;
    });
    return result;
}
QByteArray request(QString url, const std::atomic_bool &stop, QDeadlineTimer deadline) {
    return metadataResponse(url, stop, deadline).body;
}
} // namespace sa

#include "library.hpp"
namespace sa {
QString officialDigest(const SavedPackage &p, const std::atomic_bool &stop) {
    if (!version(p.release.tag))
        throw Failure{Phase::Integrity};
    auto base = QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases/");
    auto metadata = QJsonDocument::fromJson(
                        request(base + "tags/" + q(p.release.tag), stop, QDeadlineTimer(29000)))
                        .object();
    auto release = discover(metadata, q(p.release.platform));
    if (release.tag != p.release.tag || !release.assetId || !release.checksumsId ||
        release.asset != p.release.asset || (release.size && release.size != p.release.size))
        throw Failure{Phase::Integrity};
    auto sums = request(base + "assets/" + QString::number(release.checksumsId), stop,
                        QDeadlineTimer(29000));
    auto digest = expectedDigest(sums, q(release.asset));
    if (!release.digest.empty() && q(release.digest) != "sha256:" + digest)
        throw Failure{Phase::Integrity};
    return digest;
}
} // namespace sa

namespace sa {
namespace {
const QString releaseBase =
    QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases");

MetadataResponse readMetadata(QString url, const std::atomic_bool &stop, QDeadlineTimer deadline,
                              const MetadataGet &get) {
    if (stop || deadline.hasExpired())
        throw Failure{Phase::Interrupted};
    auto response = get ? get(url, stop, deadline) : metadataResponse(url, stop, deadline);
    if (stop || deadline.hasExpired())
        throw Failure{Phase::Interrupted};
    if (response.body.size() > 2 * 1024 * 1024)
        throw Failure{Phase::Integrity};
    return response;
}

// GitHub also uses the immutable numeric repository route in Link headers.
// Parse pagination only and rebuild all requests against releaseBase.
bool hasNext(const QByteArray &header, int page) {
    if (header.isEmpty())
        return false;
    static const QRegularExpression link(
        R"link(^<([^>]+)>\s*;\s*rel="(next|last|prev|first)"$)link");
    bool next = false;
    for (auto part : header.split(',')) {
        auto match = link.match(QString::fromLatin1(part.trimmed()));
        if (!match.hasMatch())
            throw Failure{Phase::Integrity};
        QUrl url(match.captured(1), QUrl::StrictMode);
        QUrlQuery query(url);
        if (!url.isValid() || url.hasFragment() ||
            (url.adjusted(QUrl::RemoveQuery).toString() != releaseBase &&
             url.adjusted(QUrl::RemoveQuery).toString() !=
                 "https://api.github.com/repositories/1446353908/releases") ||
            query.queryItems().size() != 2 || query.queryItemValue("per_page") != "30" ||
            query.queryItemValue("page").toInt() <= 0)
            throw Failure{Phase::Integrity};
        if (match.captured(2) != "next")
            continue;
        if (next || query.queryItemValue("page") != QString::number(page + 1))
            throw Failure{Phase::Integrity};
        next = true;
    }
    return next;
}

Notes parseNotes(const QJsonObject &obj) {
    auto body = obj["body"];
    Notes n{body.toString().toStdString(), obj["published_at"].toString().toStdString(),
            obj["updated_at"].toString().toStdString()};
    n.status = !body.isString() && !body.isNull() ? NotesStatus::Failed
               : n.body.empty()                   ? NotesStatus::Empty
                                                  : NotesStatus::Published;
    return n;
}

bool validAsset(const Release &r) {
    static const QRegularExpression digest("^sha256:[0-9a-f]{64}$");
    return r.assetId && r.checksumsId && r.assetId != r.checksumsId &&
           (r.digest.empty() || digest.match(q(r.digest)).hasMatch());
}
} // namespace

std::vector<Candidate> listReleases(const QStringList &builds, const std::atomic_bool &stop,
                                    MetadataGet get) {
    QDeadlineTimer deadline(29000);
    qsizetype bytes = 0;
    QMap<QString, QJsonObject> unique;
    for (int page = 1;; ++page) {
        if (page > 100)
            throw Failure{Phase::Integrity};
        auto response = readMetadata(releaseBase + "?per_page=30&page=" + QString::number(page),
                                     stop, deadline, get);
        bytes += response.body.size();
        if (bytes > 32 * 1024 * 1024)
            throw Failure{Phase::Integrity};
        auto doc = QJsonDocument::fromJson(response.body);
        if (!doc.isArray() || doc.array().size() > 30)
            throw Failure{Phase::Integrity};
        for (const auto &row : doc.array()) {
            if (!row.isObject())
                throw Failure{Phase::Integrity};
            const auto obj = row.toObject();
            auto tag = obj["tag_name"].toString();
            if (obj["prerelease"].toBool(true) || obj["draft"].toBool(true) ||
                obj["id"].toInteger() <= 0 || !version(tag.toStdString()))
                continue;
            auto existing = unique.find(tag);
            if (existing == unique.end())
                unique.insert(tag, obj);
            else if (existing.value() != obj)
                existing.value() = {}; // Never choose between conflicting records for one tag.
        }
        if (!hasNext(response.link, page))
            break;
    }
    std::vector<Candidate> result;
    for (const auto &obj : std::as_const(unique)) {
        if (stop || deadline.hasExpired())
            throw Failure{Phase::Interrupted};
        if (obj.isEmpty())
            continue;
        auto notes = std::make_shared<const Notes>(parseNotes(obj));
        for (const auto &build : builds) {
            auto r = discover(obj, build);
            if (build == "macos-arm64" && builds.contains("macos-universal") &&
                discoverAppleSilicon(obj).platform != "macos-arm64")
                continue;
            if (validAsset(r))
                result.push_back({std::move(r), false, false, true, notes});
        }
    }
    std::stable_sort(result.begin(), result.end(), [](const Candidate &a, const Candidate &b) {
        return a.release.numeric() > b.release.numeric();
    });
    return result;
}

Candidate exactRelease(QString tag, QString build, const std::atomic_bool &stop, MetadataGet get) {
    if (!version(tag.toStdString()))
        throw Failure{Phase::Integrity};
    auto reply = readMetadata(releaseBase + "/tags/" + tag, stop, QDeadlineTimer(29000), get);
    auto obj = QJsonDocument::fromJson(reply.body).object();
    auto r = discover(obj, build);
    if (!validAsset(r) || q(r.tag) != tag)
        throw Failure{Phase::Integrity};
    return {std::move(r), false, false, true, std::make_shared<const Notes>(parseNotes(obj))};
}

Notes releaseNotes(const Release &r, const std::atomic_bool &stop, MetadataGet get) {
    if (!r.id || !version(r.tag))
        throw Failure{Phase::Integrity};
    auto reply =
        readMetadata(releaseBase + "/" + QString::number(r.id), stop, QDeadlineTimer(29000), get);
    auto obj = QJsonDocument::fromJson(reply.body).object();
    auto actual = discover(obj, q(r.platform));
    if (actual.id != r.id || actual.tag != r.tag || !validAsset(actual) ||
        (r.assetId && r.assetId != actual.assetId) ||
        (r.size && actual.size && r.size != actual.size) ||
        (!r.digest.empty() && !actual.digest.empty() && actual.digest != r.digest &&
         actual.digest != "sha256:" + r.digest))
        throw Failure{Phase::Integrity};
    return parseNotes(obj);
}
} // namespace sa
