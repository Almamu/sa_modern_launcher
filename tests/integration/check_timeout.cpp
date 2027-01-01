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
                CHECK(!request.claimLaunch);
                QThread::msleep(120);
                CHECK(!stop);
                if (!success)
                    request.lookupFinished(true); // late reply
                s.phase = success ? Phase::Ready : Phase::Offline;
                send(s);
            },
            [&](Snapshot s) {
                last = s;
                if (s.phase == Phase::LocalCheck)
                    warning = clock.elapsed();
                if (s.phase == Phase::Ready || s.phase == Phase::Offline)
                    app.quit();
            },
            60);
        QTimer guard;
        guard.setSingleShot(true);
        QObject::connect(&guard, &QTimer::timeout, &app, &QCoreApplication::quit);
        guard.start(5000);
        runner.send(Command::Start);
        app.exec();
        CHECK(last.phase == (success ? Phase::Ready : Phase::Offline));
        CHECK(success ? warning == -1 : (warning > 0 && warning <= 30000));
        fprintf(stderr, "lookup success=%d warning=%lld elapsed=%lld\n", success,
                (long long)warning, (long long)clock.elapsed());
        runner.send(Command::Close);
    }
    // Closing revokes a pending claim without blocking the GUI thread. If the
    // worker has already claimed the handoff, shutdown must not undo it.
    for (auto phase : {Phase::Checking, Phase::Download, Phase::Verifying, Phase::Installing,
                       Phase::Starting, Phase::Done}) {
        std::atomic_int launches = 0;
        bool closed = false;
        Runner *active = nullptr;
        Runner runner(
            [&](Request request, Publish publish, const std::atomic_bool &stop) {
                Snapshot s;
                auto home = std::make_shared<Home>();
                home->target.release.tag = "v1.0.0";
                home->target.installed = true;
                s.home = home;
                if (request.command == Command::Start && phase != Phase::Checking) {
                    s.phase = Phase::Ready;
                    publish(s);
                    return;
                }
                if (phase == Phase::Done) {
                    CHECK(request.claimLaunch());
                    ++launches;
                }
                s.phase = phase == Phase::Done ? Phase::Starting : phase;
                publish(s);
                while (!stop)
                    QThread::msleep(1);
                if (request.claimLaunch && request.claimLaunch())
                    ++launches;
                s.phase = Phase::Done;
                publish(s);
            },
            [&](Snapshot s) {
                if (s.phase == Phase::Ready) {
                    CHECK(active->send(Command::Play));
                    CHECK(!active->send(Command::Play));
                    CHECK(!active->send(Command::Settings));
                } else if (s.phase != Phase::Closing) {
                    CHECK(!closed);
                    closed = true;
                    CHECK(active->send(Command::Close));
                }
            });
        active = &runner;
        CHECK(runner.send(Command::Start));
        QElapsedTimer elapsed;
        elapsed.start();
        while (runner.busy() && elapsed.elapsed() < 3000) {
            app.processEvents();
            QThread::msleep(1);
        }
        CHECK(closed && !runner.busy() && launches == (phase == Phase::Done ? 1 : 0));
    }
}
