#pragma once
#include "ports.hpp"
#include <QObject>
#include <QThread>
#include <QTimer>
namespace sa {
class Runner : public QObject {
    Session session;
    Work work;
    Publish show;
    QThread *worker = nullptr;
    std::atomic_bool stop = false;
    std::atomic_bool launchAvailable = false;
    QTimer deadline;
    int budget;

  public:
    Runner(Work w, Publish p, int ms = 29800) : work(std::move(w)), show(std::move(p)), budget(ms) {
        deadline.setSingleShot(true);
        deadline.setTimerType(Qt::PreciseTimer);
        connect(&deadline, &QTimer::timeout, this, [this] {
            auto s = session.state();
            if (s.phase != Phase::Checking)
                return;
            s.phase = Phase::LocalCheck;
            s.lookupFailed = true;
            show(s);
        });
    }
    ~Runner();
    void send(Command);
    void replace(Work next) { work = std::move(next); }
    bool busy() const { return worker && worker->isRunning(); }
};
} // namespace sa
