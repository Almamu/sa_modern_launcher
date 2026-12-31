#include "../support/session_fixture.hpp"
#include "adapters/io.hpp"
#include "runtime/runner.hpp"
#include <QtCore>
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QElapsedTimer timer;
    timer.start();
    Snapshot result;
    LocalGame local{"game", "linux-x86-64", "v1.0.0", "", "hash"};
    for (auto message : {"API rate limit exceeded", "Service Unavailable"}) {
        auto release = discover(QJsonObject{{"message", message}}, "linux-x86-64");
        CHECK(decide(local, release, false) == Phase::Offline);
        CHECK(decide(LocalGame{}, release, false) == Phase::Blocked);
    }
    CHECK(readJson(":/missing/receipt.json").isEmpty());
    Runner runner(
        [](bool, Publish send, const std::atomic_bool &stop) {
            Snapshot s;
            s.phase = Phase::Checking;
            send(s);
            while (!stop)
                QThread::msleep(1);
            s.phase = Phase::Starting;
            send(s);
        },
        [&](Snapshot s) {
            result = s;
            if (s.phase == Phase::Timeout)
                app.quit();
        });
    runner.send(Command::Start);
    QTimer::singleShot(31000, &app, &QCoreApplication::quit);
    app.exec();
    CHECK(result.phase == Phase::Timeout);
    fprintf(stderr, "timeout at %lld ms\n", (long long)timer.elapsed());
    CHECK(timer.elapsed() >= 29800 && timer.elapsed() <= 30000);
    runner.send(Command::Close);
}
