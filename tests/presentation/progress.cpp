#include "presentation/view_model.hpp"
#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include <QtWidgets>
using namespace sa;
class TransferEvents : public QObject {
  public:
    int resizes = 0, hides = 0;
    bool eventFilter(QObject *object, QEvent *event) override {
        if (event->type() == QEvent::Resize && static_cast<QWidget *>(object)->isWindow())
            ++resizes;
        if (event->type() == QEvent::Hide)
            ++hides;
        return false;
    }
};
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

    auto bar = w.findChild<QProgressBar *>();
    s.local.clear();
    s.phase = Phase::Streaming;
    s.total = 0;
    w.render(s);
    CHECK(bar->isVisible() && bar->maximum() == 0);
    CHECK(present(s).body.contains("first time"));
    app.processEvents();
    const auto initialSize = w.size();
    TransferEvents changes;
    w.installEventFilter(&changes);
    bar->installEventFilter(&changes);
    for (auto received : {1ULL, 999ULL, 1000ULL, 999999ULL, 1000000ULL, 50000000ULL, 55513448ULL}) {
        if (received >= 999999) {
            s.phase = Phase::Download;
            s.total = 55513448;
        }
        s.received = received;
        w.render(s);
        app.processEvents();
        CHECK(w.size() == initialSize);
        CHECK(changes.resizes == 0 && changes.hides == 0);
    }
    CHECK(bar->value() == 100);
    w.removeEventFilter(&changes);
    bar->removeEventFilter(&changes);
    s.received = 0;
    s.phase = Phase::Verifying;
    w.render(s);
    CHECK(!bar->isVisible());
    s.phase = Phase::Download;
    s.total = 100;
    s.local = "1.4.0";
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
    clock.start();
    tick.start(100);
    CHECK(app.exec() == 0);
    CHECK(first >= 0 && first <= 1000);
    fprintf(stderr, "first=%lld ms duration=%lld ms\n", (long long)first,
            (long long)clock.elapsed());
    s.phase = Phase::Installing;
    w.render(s);
    CHECK(!bar->isVisible());
}
