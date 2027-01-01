#include "../support/session_fixture.hpp"
#include "desktop/settings.hpp"
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    Session startup;
    CHECK(startup.command(Command::Start));
    auto stale = startup.state();
    stale.phase = Phase::Starting;
    ++stale.sequence;
    CHECK(startup.command(Command::Settings));
    CHECK(!startup.accept(stale));
    CHECK(!startup.consumeLaunch(stale.attempt));
    CHECK(startup.command(Command::CancelSettings));
    CHECK(!startup.accept(stale));
    for (auto mode : {StorageMode::Portable, StorageMode::Installed}) {
        Preferences p;
        p.source = "saved";
        p.gameVersion = "v1.2.3";
        Settings dialog(p, mode, {"native"}, []() { return QString{}; });
        dialog.show();
        app.processEvents();
        CHECK(dialog.findChildren<QLineEdit *>().size() ==
              (mode == StorageMode::Installed ? 1 : 2));
        dialog.findChild<QPushButton *>("browseSource")->click();
        CHECK(dialog.draft().source == "saved");
        CHECK(dialog.draft().gameVersion == p.gameVersion);
        auto buttons = dialog.findChild<QDialogButtonBox *>();
        buttons->button(QDialogButtonBox::Reset)->click();
        CHECK(dialog.draft().source.empty());
        CHECK(dialog.draft().gameVersion == p.gameVersion);
        CHECK(dialog.draft().portableGame == "Game");
        dialog.reject();
        CHECK(p.source == "saved");
    }
}
