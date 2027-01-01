#pragma once
#include "io.hpp"
#include "runtime/ports.hpp"
namespace sa {
inline bool stalled(qint64 elapsed, qint64 lastByte) { return elapsed - lastByte >= 30000; }
using Sink = std::function<void(QByteArray, qint64)>;
void receive(quint64, QString, QString, Snapshot &, Publish, std::function<void(Sink)>);
bool allowedUrl(const QUrl &);
void fetch(QUrl url, const std::atomic_bool &stop, QDeadlineTimer deadline, Sink sink);
QByteArray request(QString url, const std::atomic_bool &stop, QDeadlineTimer deadline);
struct MetadataResponse {
    QByteArray body, link;
};
using MetadataGet =
    std::function<MetadataResponse(QString, const std::atomic_bool &, QDeadlineTimer)>;
std::vector<Candidate> listReleases(const QStringList &builds, const std::atomic_bool &stop,
                                    MetadataGet get = {});
Candidate exactRelease(QString tag, QString build, const std::atomic_bool &stop,
                       MetadataGet get = {});
Notes releaseNotes(const Release &, const std::atomic_bool &stop, MetadataGet get = {});
} // namespace sa
