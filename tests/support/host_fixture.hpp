#pragma once
#include "session_fixture.hpp"
#include <QtCore>

namespace fixture {
struct Host {
    QTemporaryDir home;
    QString account = "alice", device = "one";
    bool locked = false;
    QHash<QString, QByteArray> records;
    std::chrono::milliseconds now{};
    int failAt = -1, publications = 0;
    QString path(QString kind) const { return home.filePath(account + "/" + kind); }
    QString key(QString id) const { return device + "/" + account + "/" + id; }
    QByteArray read(QString id) const { return locked ? QByteArray{} : records.value(key(id)); }
    bool save(QString id, QByteArray value) {
        if (locked)
            return false;
        records.insert(key(id), value);
        return true;
    }
    void advance(std::chrono::milliseconds delta) {
        CHECK(delta.count() >= 0);
        now += delta;
    }
    void beforePublish() {
        if (++publications == failAt)
            throw sa::Failure{sa::Phase::InstallFailed};
    }
};
} // namespace fixture
