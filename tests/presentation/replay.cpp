#include "desktop/settings.hpp"
#include "desktop/operation.hpp"
#include "desktop/library.hpp"
#include "../support/session_fixture.hpp"
#include "desktop/window.hpp"
#include <QtTest/QTest>
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
#ifdef Q_OS_MACOS
    // Cocoa runs NSAlert in a nested modal loop. Keep dialogs in the Qt widget
    // hierarchy for automated capture while retaining the native Cocoa style.
    QCoreApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
#endif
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
            if (i == 23)
                continue;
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
        auto save = [&](QWidget &widget, QString id) {
            widget.show();
            app.processEvents();
            if (style == host() && !out.isEmpty()) {
                QTest::qWait(50);
                CHECK(widget.grab().save(out + "/" + id + ".png"));
            }
        };
        s.runtime = s.folder + "/Game/Runtime";
        s.build = style == Style::Windows ? "windows-x64"
                  : style == Style::Mac   ? "macos-universal"
                                          : "linux-x86-64";
        s.local = "v1.5.0";
        s.target = "v1.5.0";
        auto state = [&](QString id, Phase phase, bool failed = false, std::string detail = {}) {
            s.phase = phase;
            s.lookupFailed = failed;
            s.detail = detail;
            w.render(s);
            save(w, id);
            if (s.retry()) {
                auto focus = qobject_cast<QPushButton *>(w.focusWidget());
                CHECK(focus && focus->text() != "Play installed");
            }
        };
        s.local.clear();
        for (int i : {1, 2, 3, 4, 5, 10, 11, 12, 13, 17, 18, 19}) {
            s.total = i == 2 ? 100000000 : 0;
            state(QString("install-S%1").arg(i, 2, 10, QChar('0')), Phase(i), false,
                  "models/gta3.img");
        }
        s.local = "v1.5.0";
        s.operation = Operation::Repair;
        state("S20b", Phase::Installing);
        s.operation = Operation::Inspect;
        state("S06", Phase::Starting);
        state("S14", Phase::Permission);
        state("S15", Phase::Space, false, "250");
        state("S16", Phase::Protected, false, "settings.ini");
        state("V01", Phase::Checking);
        state("V16", Phase::NoPackage, true);
        state("V17", Phase::LocalCheck, true);
        state("V18", Phase::InstallingOffline, true);
        state("V19", Phase::OfflineInstall, true);
        Command pressed = Command::Close;
        w.send = [&](Command c) { pressed = c; };
        QTest::keyClick(&w, Qt::Key_Return);
        CHECK(pressed == Command::Retry);
        w.send = {};
        state("V20", Phase::MissingArchive);
        state("V20a", Phase::MissingArchive, true);
        state("V21", Phase::DamagedArchive);
        state("V21a", Phase::DamagedArchive, true);
        state("V22", Phase::UnsafeRepair, false, "game");
        state("V22a", Phase::UnsafeRepair, true, "game");
        state("V22b", Phase::UnsafeRepair);
        state("V22c", Phase::UnsafeRepair, true);
        state("V23", Phase::Stalled);
        state("V24", Phase::Permission);
        s.installed = true;
        state("V25", Phase::Checking);
        Preferences prefs;
        prefs.source = s.folder;
        auto build = QString::fromStdString(s.build);
        auto path = QString::fromStdString(s.folder);
        for (bool portable : {true, false}) {
            Settings settings(prefs, portable ? StorageMode::Portable : StorageMode::Installed,
                              {build});
            save(settings, portable ? "V02" : "V05");
            QMessageBox confirm;
            configureTransfer(confirm, portable, path + "/Game/Runtime", path + "/Copy", 3,
                              120000000);
            save(confirm, portable ? "V06" : "V26");
            QProgressDialog progress;
            configureProgress(progress, portable ? migrationStatus(path + "/Copy", 2, 3)
                                                 : "Creating portable copy…");
            save(progress, portable ? "V07" : "V27");
        }
        {
            ArchiveDialog archives({"v1.5.0 · " + build, "v1.4.0 · " + build});
            save(archives, "V09");
            VerifyDialog verify("v1.5.0", build,
                                "gtasa-pc-v1.5.0-" + build +
                                    (style == Style::Gnome ? ".tar.xz" : ".zip"));
            save(verify, "V13");
            for (auto label : verify.findChildren<QLabel *>())
                if (label->text().startsWith("gtasa-pc-"))
                    CHECK(label->width() >= label->fontMetrics().horizontalAdvance(label->text()));
            QProgressDialog incoming;
            configureProgress(incoming, "Checking shared archives…");
            save(incoming, "V11");
        }
        auto notice = [&](QString id, Notice kind, QString detail = {}) {
            QMessageBox box;
            configureNotice(box, kind, detail);
            save(box, id);
        };
        notice("V03", Notice::MissingSource, path);
        QInputDialog picker;
        picker.setWindowTitle("Choose your game folder");
        picker.setLabelText("Select the installation to use.");
        picker.setComboBoxItems({path, path + " 2", "Browse…"});
        save(picker, "V04");
        picker.hide();
        notice("V08", Notice::MigrationFailed);
        notice("V10", Notice::ConfirmShare, "2");
        notice("V12", Notice::Result, "Added 1 · Skipped 1 · Rejected 0");
        notice("V14", Notice::Rejected);
        notice("V15", Notice::Verified, "v1.5.0 · " + build);
        notice("V28", Notice::ExportFailed, "Free up 120 MB and retry.");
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
