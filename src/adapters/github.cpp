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
void fetch(QUrl url, const std::atomic_bool &stop, QDeadlineTimer deadline, Sink sink) {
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
            return;
        break;
    }
    throw Failure{Phase::Interrupted};
}
QByteArray request(QString url, const std::atomic_bool &stop, QDeadlineTimer deadline) {
    QByteArray result;
    fetch(QUrl(url), stop, deadline, [&](QByteArray data, qint64) {
        if (result.size() + data.size() > 2 * 1024 * 1024)
            throw Failure{Phase::Integrity};
        result += data;
    });
    return result;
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
