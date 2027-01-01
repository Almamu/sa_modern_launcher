#include "presentation/view_model.hpp"
#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include <QtTest/QTest>
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    for (auto style : {Style::Windows, Style::Mac, Style::Gnome}) {
        Window w(style);
        w.show();
        for (auto p :
             {Phase::MissingArchive, Phase::DamagedArchive, Phase::UnsafeRepair, Phase::LocalCheck})
            for (bool offline : {false, true}) {
                Snapshot s;
                s.phase = p;
                s.lookupFailed = offline;
                w.render(s);
                app.processEvents();
                CHECK(s.play() == (p == Phase::MissingArchive || p == Phase::DamagedArchive));
                CHECK(!present(s).body.isEmpty());
                if (p != Phase::LocalCheck)
                    CHECK(present(s).body.contains("couldn’t check") == offline);
            }
        Command action = Command::Start;
        w.send = [&](auto c) { action = c; };
        for (auto p : {Phase::Offline, Phase::Unknown, Phase::Blocked, Phase::Integrity,
                       Phase::RecoveryFailed}) {
            Snapshot s;
            s.phase = p;
            w.render(s);
            app.processEvents();
            bool play = false, exit = false;
            for (auto b : w.findChildren<QPushButton *>())
                if (b->isVisible()) {
                    play |= b->text() == "Play installed";
                    exit |= b->text() == (style == Style::Windows ? "Exit" : "Quit");
                }
            CHECK(play == s.play());
            CHECK(exit);
            CHECK(w.focusWidget());
            CHECK(qobject_cast<QPushButton *>(w.focusWidget())->text() == "Retry");
            QTest::keyClick(&w, Qt::Key_Return);
            CHECK(action == Command::Retry);
            const int count = s.play() ? 3 : 2;
            for (int i = 0; i < count; ++i) {
                auto button = qobject_cast<QPushButton *>(w.focusWidget());
                CHECK(button);
                auto expected = button->text() == "Retry"            ? Command::Retry
                                : button->text() == "Play installed" ? Command::Play
                                                                     : Command::Close;
                action = Command::Start;
                QTest::keyClick(button, Qt::Key_Return);
                CHECK(action == (style == Style::Mac ? Command::Retry : expected));
                QTest::keyClick(button, Qt::Key_Tab);
            }
        }
    }
}
