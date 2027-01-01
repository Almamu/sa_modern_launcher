#include "runner.hpp"
namespace sa {
Runner::~Runner() {
    launchAvailable = false;
    stop = true;
    if (worker) {
        worker->wait();
        delete worker;
    }
}
void Runner::send(Command c) {
    if (!session.command(c))
        return;
    if (c == Command::Close || c == Command::Settings) {
        launchAvailable = false;
        deadline.stop();
        stop = true;
        return;
    }
    if (worker) {
        worker->wait();
        delete worker;
    }
    stop = false;
    launchAvailable = true;
    auto attempt = session.state().attempt;
    worker = QThread::create([this, attempt, c] {
        uint64_t seq = 0;
        Publish emitState = [&](Snapshot s) {
            s.attempt = attempt;
            s.sequence = ++seq;
            QMetaObject::invokeMethod(
                this,
                [this, s] {
                    if (session.accept(s)) {
                        if (s.phase == Phase::Checking)
                            deadline.start(budget);
                        else
                            deadline.stop();
                        show(s);
                    }
                },
                Qt::QueuedConnection);
        };
        try {
            auto settled = [this, attempt](bool success) {
                QMetaObject::invokeMethod(
                    this,
                    [this, attempt, success] {
                        auto s = session.state();
                        if (s.attempt != attempt || !deadline.isActive() || stop)
                            return;
                        deadline.stop();
                        if (!success) {
                            s.phase = Phase::LocalCheck;
                            s.lookupFailed = true;
                            show(s);
                        }
                    },
                    Qt::QueuedConnection);
            };
            work({c, attempt, [this] { return launchAvailable.exchange(false); }, settled},
                 emitState, stop);
        } catch (const Failure &f) {
            Snapshot s;
            s.phase = f.phase;
            s.detail = f.detail;
            emitState(s);
        }
    });
    worker->start();
}
} // namespace sa
