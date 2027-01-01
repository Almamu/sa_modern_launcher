#pragma once
#include "ports.hpp"
#include <QObject>
#include <QThread>
#include <QTimer>
#include <mutex>
namespace sa {
class Runner : public QObject {
    struct Ticket {
        std::atomic_bool stop{false}, launch{false};
        void revoke() {
            launch = false;
            stop = true;
        }
    };
    Session session;
    Work work;
    Publish show;
    std::shared_ptr<Ticket> active;
    QList<QThread *> workers;
    std::mutex serial;
    QTimer deadline;
    int budget;

  public:
    Runner(Work w, Publish p, int ms = 29800);
    ~Runner();
    bool send(Command, Choice = {});
    void replace(Work next) { work = std::move(next); }
    bool busy() const { return !workers.empty(); }
};
} // namespace sa
