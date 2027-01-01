#pragma once
#include "core/transaction.hpp"
#include "inspect.hpp"
#include "runtime/ports.hpp"
namespace sa {
inline void requireSpace(quint64 needed, qint64 available) {
    if (available < 0)
        throw Failure{Phase::Permission};
    if (needed > quint64(available)) {
        auto deficit = needed - quint64(available);
        throw Failure{Phase::Space, std::to_string(1 + (deficit - 1) / 1048576)};
    }
}
struct Swap {
    QString before, after;
};
using Plan = QMap<QString, Swap>;
struct Store {
    QString root, base, stage, backup, rootIdentity;
    explicit Store(QString path);
    bool pending() const;
    void prepare();
    void begin(const Plan &);
    void move(QString path, bool save);
    void commit();
    void recover();
    void cleanup();
    void validate() const;
};
void safeMove(QString root, QString from, QString to);
void syncPath(QString path);
QString fingerprint(QString file);
QByteArray download(const Release &, QString path, Snapshot &, Publish, const std::atomic_bool &);
Inspection activate(Store &, const Inspection &, const Release &, QString path, QString digest,
                    Snapshot &, Publish, const std::atomic_bool &);
Inspection apply(Store &, const Inspection &, const Release &, Snapshot &, Publish,
                 const std::atomic_bool &);
} // namespace sa
