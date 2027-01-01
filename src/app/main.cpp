#include "archives.hpp"
#include "adapters/transfer.hpp"
#include "desktop/operation.hpp"
#include "desktop/settings.hpp"
#include "desktop/window.hpp"
#include "runtime/runner.hpp"
#include "runtime/workflow.hpp"
#include <QtWidgets>
using namespace sa;
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    QCoreApplication::setApplicationName("sa_modern");
    QCoreApplication::setApplicationVersion(QStringLiteral(SA_LAUNCHER_VERSION));
    // Deployment smoke test. Load the real platform plugin without touching user state.
    if (app.arguments().value(1) == "--check-distribution") {
        if (QImage(":/branding/banner.png").isNull())
            return 3;
        const auto defaults = nativeStorage();
        const auto expected = app.arguments().value(2);
        if (expected == "portable")
            return defaults.mode == StorageMode::Portable && !defaults.managedUpdates ? 0 : 1;
        if (expected == "installed" || expected == "package-managed")
            return defaults.mode == StorageMode::Installed &&
                           defaults.managedUpdates == (expected == "package-managed")
                       ? 0
                       : 1;
        return 2;
    }
    Window window;
    auto paths = nativeStorage();
    if (switched(paths))
        paths = installedStorage();
    Preferences prefs;
    try {
        prefs = loadPreferences(paths);
    } catch (Failure) {
        QMessageBox::warning(
            nullptr, QObject::tr("Launcher settings"),
            QObject::tr("Check the saved settings and select your game folder again."));
    }
    auto select = [&] {
        auto matches = candidates(paths.home);
        QString choice;
        if (matches.size() == 1)
            choice = matches.front();
        else if (matches.size() > 1) {
            auto choices = matches;
            choices << QObject::tr("Browse…");
            bool ok = false;
            choice = QInputDialog::getItem(nullptr, QObject::tr("Choose your game folder"),
                                           QObject::tr("Select the installation to use."), choices,
                                           0, false, &ok);
            if (!ok)
                return false;
            if (choice == choices.last())
                choice.clear();
        }
        if (choice.isEmpty())
            choice = QFileDialog::getExistingDirectory(
                nullptr, QObject::tr("Locate your game data"), q(prefs.source));
        if (choice.isEmpty())
            return false;
        prefs.source = QFileInfo(choice).canonicalFilePath().toStdString();
        if (!candidates(paths.home, q(prefs.source)).contains(q(prefs.source))) {
            QMessageBox::warning(nullptr, QObject::tr("Game files missing"),
                                 QObject::tr("Choose a supported PC game folder."));
            prefs.source.clear();
            return false;
        }
        try {
            savePreferences(paths, prefs);
        } catch (Failure) {
            QMessageBox::warning(
                nullptr, QObject::tr("Launcher settings"),
                QObject::tr("Couldn’t save settings. This selection applies to this session."));
        }
        return true;
    };
    if (prefs.source.empty() && !select())
        return 0;
    auto evidence = nativeEvidence();
    auto makeWork = [&] {
        return workflow(q(prefs.source), configuredPaths(paths, prefs), evidence, prefs);
    };
    Runner runner(makeWork(), [&](Snapshot s) {
        if (s.home && s.home->inventory && !s.home->pending)
            prefs.gameVersion = s.home->choice.tag;
        if (s.phase == Phase::Done)
            app.quit();
        else
            window.render(s);
    });
    bool editing = false;
    bool importing = false;
    std::function<void()> edit;
    edit = [&] {
        if (runner.busy()) {
            QTimer::singleShot(40, &window, edit);
            return;
        }
        // A selection may have committed just before Settings cancelled its view event.
        try {
            prefs.gameVersion = loadPreferences(paths).gameVersion;
        } catch (Failure) {
            // Keep the last in-memory choice when the settings file is inaccessible.
        }
        const auto current = configuredPaths(paths, prefs);
        Settings dialog(prefs, paths.mode, compatibleBuilds(), {}, &window, paths.home);
        dialog.manage = [&] { manageArchives(&dialog, current, evidence); };
        dialog.transfer = [&] {
            bool portable = paths.mode == StorageMode::Portable;
            auto to = installedStorage();
            auto dest = portable ? to.runtime
                                 : QFileDialog::getExistingDirectory(
                                       &dialog, QObject::tr("Export a portable copy"));
            if (dest.isEmpty())
                return;
            auto payload = portablePayload(paths);
            QList<SavedPackage> packages;
            if (!perform(&dialog, QObject::tr("Checking saved packages…"), [&](const auto &) {
                    packages = Library(current.archives, evidence).verified();
                }))
                return;
            auto size = transferSize(current, packages, portable ? QString{} : payload);
            QMessageBox confirm(&dialog);
            configureTransfer(confirm, portable, current.runtime, dest, packages.size(), size);
            if (confirm.exec() != QMessageBox::Ok)
                return;
            std::atomic_int completed = 0;
            std::function<QString()> status;
            if (portable)
                status = [&] { return migrationStatus(dest, completed.load(), packages.size()); };
            if (perform(
                    &dialog, QObject::tr("Creating portable copy…"),
                    [&](const auto &stop) {
                        if (portable)
                            migrate(current, to, prefs, packages, stop,
                                    [&](int n) { completed = n; });
                        else
                            exportPortable(current, dest, payload, packages, stop);
                    },
                    portable ? Notice::MigrationFailed : Notice::ExportFailed, status) &&
                portable) {
                paths = to;
                prefs = loadPreferences(paths);
                dialog.reject();
            }
        };
        if (importing) {
            manageArchives(&window, current, evidence, true);
            importing = false;
        } else
            while (dialog.exec() == QDialog::Accepted) {
                auto draft = dialog.draft();
                try {
                    if (draft.source.empty()) {
                        auto detected = candidates(paths.home);
                        if (detected.size() != 1)
                            throw Failure{Phase::Invalid};
                        draft.source = detected.front().toStdString();
                    }
                    if (!perform(&dialog, QObject::tr("Checking local files…"),
                                 [&](const auto &stop) {
                                     inspectSource(q(draft.source), stop);
                                     if (!stop)
                                         savePreferences(paths, draft);
                                     else
                                         throw Failure{Phase::Interrupted};
                                 }))
                        continue;
                    prefs = draft;
                    break;
                } catch (const Failure &) {
                    QMessageBox::warning(&dialog, QObject::tr("Launcher settings"),
                                         QObject::tr("Check the selected game folder."));
                }
            }
        runner.replace(makeWork());
        editing = false;
        runner.send(Command::CancelSettings);
    };
    QTimer closing;
    QObject::connect(&closing, &QTimer::timeout, &app, [&] {
        if (!runner.busy())
            app.quit();
    });
    window.choose = [&](Choice choice) { runner.send(Command::Select, choice); };
    window.send = [&](Command c) {
        if (c == Command::Settings || c == Command::Import) {
            if (editing || !runner.send(Command::Settings))
                return;
            editing = true;
            importing = c == Command::Import;
            QTimer::singleShot(0, &window, edit);
            return;
        }
        runner.send(c);
        if (c == Command::Close)
            closing.start(25);
    };
    Snapshot initial;
    auto home = std::make_shared<Home>();
    home->managedUpdates = paths.managedUpdates;
    initial.home = home;
    initial.phase = Phase::Checking;
    initial.runtime = paths.runtime.toStdString();
    initial.installed = paths.mode == StorageMode::Installed;
    window.render(initial);
    window.show();
    runner.send(Command::Start);
    return app.exec();
}
