#include "runner.hpp"
namespace sa {
Runner::~Runner() {
    stop = true;
    if (worker) {
        worker->wait();
        delete worker;
    }
}
void Runner::send(Command c) {
    if (!session.command(c))
        return;
    if (c == Command::Close) {
        stop = true;
        return;
    }
    if (worker) {
        worker->wait();
        delete worker;
    }
    stop = false;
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
            work(c == Command::Play, emitState, stop);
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
