#include "../support/session_fixture.hpp"
#include "desktop/library.hpp"
#include "presentation/view_model.hpp"
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    VerifyDialog dialog("v8.10.0", "linux-x86-64", "release.tar.xz");
    CHECK(dialog.digest().isEmpty());
    auto field = dialog.findChild<QLineEdit *>();
    field->setText("bad");
    CHECK(!field->hasAcceptableInput());
    field->setText(QString(64, 'F'));
    CHECK(field->hasAcceptableInput() && dialog.digest() == QString(64, 'f'));
    ArchiveDialog packages({"v8.10.0 · linux-x86-64", "v8.9.0 · windows-x64"});
    auto list = packages.findChild<QListWidget *>();
    CHECK(list && list->count() == 2);
    CHECK(list->item(0)->checkState() == Qt::Unchecked);
    list->item(1)->setCheckState(Qt::Checked);
    CHECK(list->item(0)->checkState() == Qt::Unchecked);
    CHECK(list->item(1)->text().contains("windows-x64"));
    Snapshot s;
    s.phase = Phase::OfflineInstall;
    CHECK(s.play() && present(s).body.contains("newer"));
    s.phase = Phase::NoPackage;
    CHECK(!s.play());
}
