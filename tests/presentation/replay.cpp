#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include <QtTest/QTest>
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    qInfo() << QSysInfo::prettyProductName() << QSysInfo::currentCpuArchitecture()
            << app.platformName() << app.devicePixelRatio();
    auto out = qEnvironmentVariable("SA_CAPTURE_DIR");
    if (!out.isEmpty())
        CHECK(QDir().mkpath(out));
    for (auto style : {Style::Windows, Style::Mac, Style::Gnome}) {
        Window w(style);
        w.show();
        Snapshot s;
        s.folder = style == Style::Windows ? "C:/Games/SA"
                   : style == Style::Mac   ? "/Users/alex/Games/SA"
                                           : "/home/alex/Games/SA";
        s.local = "1.4.0";
        s.target = "1.5.0";
        s.received = 62000000;
        for (int i = 1; i <= 25; ++i) {
            s.phase = Phase(i);
            s.total = i == 2 ? 100000000 : 0;
            s.detail = i == 15                   ? "250"
                       : i == 16                 ? "settings.ini"
                       : i == 22                 ? "plugin.asi"
                       : style == Style::Windows ? "gta_sa.exe"
                                                 : "gta_sa";
            w.render(s);
            app.processEvents();
            int buttons = 0;
            for (auto b : w.findChildren<QPushButton *>())
                buttons += b->isVisible();
            CHECK(buttons == (s.retry() ? s.play() ? 3 : 2 : 0));
            auto bar = w.findChild<QProgressBar *>();
            CHECK(bar->isVisible() == (i == 2 || i == 3));
            if (i == 2)
                CHECK(bar->value() == 62);
            if (i == 3)
                CHECK(bar->maximum() == 0);
            for (auto l : w.findChildren<QLabel *>())
                CHECK(l->textFormat() == Qt::PlainText);
            if (s.retry()) {
                auto focus = qobject_cast<QPushButton *>(w.focusWidget());
                CHECK(focus && focus->text() == "Retry");
                QSet<QWidget *> visited;
                for (int n = 0; n < buttons; ++n) {
                    auto current = w.focusWidget();
                    CHECK(current && current->isVisible() && !visited.contains(current));
                    visited.insert(current);
                    QTest::keyClick(current, Qt::Key_Tab);
                }
                CHECK(w.focusWidget() == focus);
            }
            if (style == host() && !out.isEmpty()) {
                auto id = i <= 22 ? QString("S%1").arg(i, 2, 10, QChar('0'))
                                  : QStringList{"S09b", "S21b", "S21c"}[i - 23];
                QTest::qWait(50);
                CHECK(w.grab().save(out + "/" + id + ".png"));
            }
            int closes = 0;
            w.send = [&](Command c) {
                CHECK(c == Command::Close);
                ++closes;
            };
            CHECK(w.close());
            CHECK(closes == 1);
            w.send = {};
            w.show();
        }
        s.phase = Phase::Invalid;
        s.folder += QString("/Installation with spaces/Backup").repeated(5).toStdString();
        w.render(s);
        app.processEvents();
        for (auto label : w.findChildren<QLabel *>()) {
            if (label->isVisible() && label->text().contains("Backup")) {
                CHECK(label->wordWrap());
                CHECK(label->heightForWidth(label->width()) <= label->height() + 1);
            }
        }
    }
}
