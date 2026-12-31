#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Window w;
    w.show();
    Snapshot s;
    s.phase = Phase::Download;
    s.total = 100;
    s.target = "1.5.0";
    s.local = "1.4.0";
    QElapsedTimer clock;
    clock.start();
    auto bar = w.findChild<QProgressBar *>();
    QTimer tick;
    tick.setTimerType(Qt::PreciseTimer);
    qint64 first = -1;
    QObject::connect(&tick, &QTimer::timeout, &app, [&] {
        s.received++;
        w.render(s);
        if (!bar->isVisible() || bar->value() != int(s.received))
            app.exit(1);
        if (first < 0)
            first = clock.elapsed();
        if (s.received == 100)
            app.quit();
    });
    tick.start(100);
    CHECK(app.exec() == 0);
    CHECK(first >= 0 && first <= 1000);
    fprintf(stderr, "first=%lld ms duration=%lld ms\n", (long long)first,
            (long long)clock.elapsed());
    s.phase = Phase::Installing;
    w.render(s);
    CHECK(!bar->isVisible());
}
