#include "../support/session_fixture.hpp"
#include "runtime/runner.hpp"
#include <QtCore>
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    for (bool success : {true, false}) {
        QElapsedTimer clock;
        clock.start();
        qint64 warning = -1;
        Snapshot last;
        Runner runner(
            [&](Request request, Publish send, const std::atomic_bool &stop) {
                Snapshot s;
                s.phase = Phase::Checking;
                send(s);
                if (success)
                    request.lookupFinished(true);
                QThread::msleep(45000);
                CHECK(!stop);
                if (!success)
                    request.lookupFinished(true); // late reply
                s.phase = success ? Phase::Starting : Phase::Offline;
                send(s);
            },
            [&](Snapshot s) {
                last = s;
                if (s.phase == Phase::LocalCheck)
                    warning = clock.elapsed();
                if (s.phase == Phase::Starting || s.phase == Phase::Offline)
                    app.quit();
            });
        QTimer guard;
        guard.setSingleShot(true);
        QObject::connect(&guard, &QTimer::timeout, &app, &QCoreApplication::quit);
        guard.start(50000);
        runner.send(Command::Start);
        app.exec();
        CHECK(last.phase == (success ? Phase::Starting : Phase::Offline));
        CHECK(success ? warning == -1 : (warning > 0 && warning <= 30000));
        fprintf(stderr, "lookup success=%d warning=%lld elapsed=%lld\n", success,
                (long long)warning, (long long)clock.elapsed());
        runner.send(Command::Close);
    }
}
