#include "network.hpp"
#include "update.hpp"
namespace sa {
QByteArray download(const Release &r, QString path, Snapshot &s, Publish publish,
                    const std::atomic_bool &stop) {
    s.total = r.size;
    s.phase = r.size ? Phase::Download : Phase::Streaming;
    publish(s);
    if (!r.assetId || !r.checksumsId)
        throw Failure{Phase::Integrity};
    auto url = QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases/assets/");
    auto sums = request(url + QString::number(r.checksumsId), stop, QDeadlineTimer(30000));
    auto digest = expectedDigest(sums, q(r.asset));
    if (stop)
        throw Failure{Phase::Interrupted};
    if (!r.digest.empty() && "sha256:" + digest != q(r.digest))
        throw Failure{Phase::Integrity};
    requireSpace(r.size, QStorageInfo(QFileInfo(path).absolutePath()).bytesAvailable());
    receive(r.size, digest, path, s, publish, [&](Sink sink) {
        fetch(QUrl(url + QString::number(r.assetId)), stop, QDeadlineTimer(QDeadlineTimer::Forever),
              sink);
    });
    return sums;
}
void receive(quint64 size, QString digest, QString path, Snapshot &s, Publish publish,
             std::function<void(Sink)> source) {
    QFile out;
    auto parent = QFileInfo(path).absoluteDir();
    if (parent.dirName() == ".sa_modern_launcher")
        parent.cdUp();
    createOutput(out, parent.absolutePath(), path);
    QCryptographicHash hash(QCryptographicHash::Sha256);
    s.total = size;
    s.received = 0;
    s.phase = s.total ? Phase::Download : Phase::Streaming;
    publish(s);
    QElapsedTimer timer;
    timer.start();
    source([&](QByteArray chunk, qint64 total) {
        if (!s.total && total > 0) {
            s.total = total;
            s.phase = Phase::Download;
        }
        s.received += chunk.size();
        if ((s.total && s.received > s.total) || s.received > (8ULL << 30))
            throw Failure{Phase::Integrity};
        if (out.write(chunk) != chunk.size())
            throw Failure{Phase::Space};
        hash.addData(chunk);
        if (timer.elapsed() >= 80) {
            publish(s);
            timer.restart();
        }
    });
    publish(s);
    finishOutput(out, false);
    if ((s.total && s.received != s.total) || hash.result().toHex() != digest)
        throw Failure{Phase::Integrity};
}
} // namespace sa
