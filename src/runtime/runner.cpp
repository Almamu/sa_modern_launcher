#include "runner.hpp"
namespace sa {
Runner::Runner(Work w, Publish p, int ms) : work(std::move(w)), show(std::move(p)), budget(ms) {
    deadline.setSingleShot(true);
    deadline.setTimerType(Qt::PreciseTimer);
    connect(&deadline, &QTimer::timeout, this, [this] {
        auto s = session.state();
        if (s.phase == Phase::Checking) {
            s.phase = Phase::LocalCheck;
            s.lookupFailed = true;
            show(s);
        }
    });
}
Runner::~Runner() {
    if (active)
        active->revoke();
    for (auto *worker : workers) {
        worker->wait();
        delete worker;
    }
}
bool Runner::send(Command c, Choice choice) {
    auto before = session.state();
    if (!session.command(c))
        return false;
    if (active)
        active->revoke();
    deadline.stop();
    if (c == Command::Close || c == Command::Settings) {
        if (c == Command::Close && busy()) {
            before.phase = Phase::Closing;
            show(before);
        }
        return true;
    }
    active = std::make_shared<Ticket>();
    active->launch = session.preparing();
    auto attempt = session.state().attempt;
    auto *worker = QThread::create([this, ticket = active, attempt, c, choice, home = before.home,
                                    run = work] {
        // Queue storage operations off the GUI thread. Superseded jobs never reuse a claim.
        std::lock_guard lock(serial);
        if (ticket->stop)
            return;
        uint64_t seq = 0;
        Publish publish = [&](Snapshot s) {
            s.attempt = attempt;
            s.sequence = ++seq;
            QMetaObject::invokeMethod(
                this,
                [this, s, ticket] {
                    if (ticket->stop || !session.accept(s))
                        return;
                    if (s.phase == Phase::Checking && !deadline.isActive() && !session.preparing())
                        deadline.start(budget);
                    else if (s.phase != Phase::Checking)
                        deadline.stop();
                    show(s);
                },
                Qt::QueuedConnection);
        };
        auto settled = [this, ticket](bool success) {
            QMetaObject::invokeMethod(
                this,
                [this, ticket, success] {
                    if (ticket->stop || !deadline.isActive())
                        return;
                    deadline.stop();
                    if (!success) {
                        auto s = session.state();
                        s.phase = Phase::LocalCheck;
                        s.lookupFailed = true;
                        show(s);
                    }
                },
                Qt::QueuedConnection);
        };
        try {
            Request request{c, attempt, {}, settled, home, choice};
            if (ticket->launch)
                request.claimLaunch = [ticket] { return ticket->launch.exchange(false); };
            run(request, publish, ticket->stop);
        } catch (const Failure &f) {
            Snapshot s;
            s.phase = f.phase;
            s.detail = f.detail;
            s.home = home;
            publish(s);
        }
    });
    workers.append(worker);
    connect(worker, &QThread::finished, this, [this, worker] {
        workers.removeOne(worker);
        worker->deleteLater();
    });
    worker->start();
    return true;
}
} // namespace sa
