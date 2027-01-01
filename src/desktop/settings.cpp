#include "settings.hpp"
#include <QtWidgets>
namespace sa {
Settings::Settings(Preferences p, StorageMode mode, QStringList builds,
                   std::function<QString()> picker, QWidget *parent, QString home)
    : QDialog(parent), gameVersion(p.gameVersion) {
    auto portable = mode == StorageMode::Portable;
    setWindowTitle(tr("Launcher settings"));
    auto form = new QFormLayout(this);
    auto text = new QLabel(
        portable
            ? tr("Portable · The runtime and archives travel with this launcher. Game data stays "
                 "in the selected folder.")
            : tr("Installed · The launcher stores its files in your account’s standard folders."));
    text->setWordWrap(true);
    form->addRow(text);
    auto row = new QHBoxLayout;
    source = new QLineEdit(QString::fromStdString(p.source));
    row->addWidget(source);
    auto browse = new QPushButton(tr("Browse…"));
    browse->setObjectName("browseSource");
    row->addWidget(browse);
    form->addRow(tr("Game data"), row);
    connect(browse, &QPushButton::clicked, this, [this, picker] {
        auto path = picker ? picker()
                           : QFileDialog::getExistingDirectory(this, tr("Locate your game data"),
                                                               source->text());
        if (!path.isEmpty())
            source->setText(path);
        source->setFocus();
    });
    if (portable) {
        subdir = new QLineEdit(QString::fromStdString(p.portableGame));
        auto location = new QHBoxLayout;
        location->addWidget(subdir);
        auto choose = new QPushButton(tr("Browse…"));
        location->addWidget(choose);
        form->addRow(tr("Install in"), location);
        connect(choose, &QPushButton::clicked, this, [this, home] {
            auto selected = QFileDialog::getExistingDirectory(
                this, tr("Choose a folder beside the launcher"), home);
            if (selected.isEmpty())
                return;
            auto relative = QDir(home).relativeFilePath(selected);
            if (!validGameSubdir(relative.toStdString())) {
                QMessageBox::warning(this, tr("Launcher settings"),
                                     tr("Choose a direct subfolder beside the launcher."));
                return;
            }
            subdir->setText(relative);
        });
    }
    build = new QComboBox;
    build->addItems(builds);
    build->setCurrentText(QString::fromStdString(p.build));
    form->addRow(tr("Build"), build);
    options = new QComboBox;
    options->addItem(tr("Default"));
#ifndef Q_OS_WIN
    options->addItem(tr("Windowed"));
#endif
    options->setCurrentIndex(p.options == Preferences::Options::Windowed ? 1 : 0);
    form->addRow(tr("Launch options"), options);
    auto move = new QPushButton(portable ? tr("Change…") : tr("Export portable copy…"));
    auto storageRow = new QHBoxLayout;
    storageRow->addWidget(new QLabel(portable ? tr("Portable") : tr("Installed")), 1);
    storageRow->addWidget(move);
    form->addRow(tr("Storage"), storageRow);
    connect(move, &QPushButton::clicked, this, [this] {
        if (transfer)
            transfer();
    });
    auto archives = new QPushButton(tr("Manage…"));
    auto archiveRow = new QHBoxLayout;
    archiveRow->addWidget(new QLabel(portable ? tr("./Archives") : tr("User data folder")), 1);
    archiveRow->addWidget(archives);
    form->addRow(tr("Archives"), archiveRow);
    connect(archives, &QPushButton::clicked, this, [this] {
        if (manage)
            manage();
    });
    auto buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel |
                                        QDialogButtonBox::Reset);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    connect(buttons->button(QDialogButtonBox::Reset), &QPushButton::clicked, this, [this] {
        source->clear();
        if (subdir)
            subdir->setText("Game");
        options->setCurrentIndex(0);
        build->setCurrentIndex(0);
    });
    form->addRow(buttons);
    resize(500, sizeHint().height());
}
Preferences Settings::draft() const {
    Preferences p;
    p.gameVersion = gameVersion;
    p.source = QDir::fromNativeSeparators(source->text()).toStdString();
    if (subdir)
        p.portableGame = subdir->text().toStdString();
    p.build = build->currentText().toStdString();
    if (options->currentIndex() == 1)
        p.options = Preferences::Options::Windowed;
    return p;
}
} // namespace sa

#include "operation.hpp"
#include "core/events.hpp"
#include <future>
namespace sa {
void configureTransfer(QMessageBox &box, bool portable, QString source, QString dest, int packages,
                       quint64 size) {
    auto title = portable ? QObject::tr("Switch to installed storage?")
                          : QObject::tr("Export a portable copy?");
    auto text = portable
                    ? QObject::tr("Copy preferences, the runtime and all archives. The portable "
                                  "copy stays in place. Both use the same game folder.")
                    : QObject::tr("Copy the launcher, verified runtime and all saved archives. "
                                  "Game data and personal settings stay here.");
    text += QObject::tr("\nFrom %1\nTo %2\n%3 packages · %4 required")
                .arg(source, dest)
                .arg(packages)
                .arg(QLocale().formattedDataSize(size));
    box.setTextFormat(Qt::PlainText);
    box.setWindowTitle(QObject::tr("sa_modern Launcher"));
    box.setText(title);
    box.setInformativeText(text);
    box.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
    box.button(QMessageBox::Ok)
        ->setText(portable ? QObject::tr("Copy and switch") : QObject::tr("Export"));
    box.setDefaultButton(QMessageBox::Cancel);
}
QString migrationStatus(QString destination, int completed, int total) {
    auto path = QFontMetrics(QApplication::font())
                    .elidedText(QDir::toNativeSeparators(destination), Qt::ElideMiddle, 440);
    return QObject::
        tr("Copying your installation…\nVerifying the runtime, settings and archives.\nClosing now "
           "keeps your current setup active.\n\nArchives     %1 of %2 copied\nDestination     %3")
            .arg(completed)
            .arg(total)
            .arg(path);
}
void configureProgress(QProgressDialog &dialog, QString label) {
    dialog.setRange(0, 0);
    dialog.setLabelText(label);
    dialog.setWindowTitle(QObject::tr("sa_modern Launcher"));
    dialog.setMinimumDuration(0);
    dialog.setWindowModality(Qt::WindowModal);
}
bool perform(QWidget *parent, QString label, std::function<void(const std::atomic_bool &)> work,
             Notice failure, std::function<QString()> status) {
    std::atomic_bool stop = false;
    QProgressDialog dialog(parent);
    configureProgress(dialog, status ? status() : label);
    QEventLoop loop;
    QObject::connect(&dialog, &QProgressDialog::canceled, &loop, [&] { stop = true; });
    auto future = std::async(std::launch::async, [&] { work(stop); });
    QTimer poll;
    QObject::connect(&poll, &QTimer::timeout, &loop, [&] {
        if (status && !stop) {
            const auto text = status();
            if (dialog.labelText() != text)
                dialog.setLabelText(text);
        }
        if (future.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            loop.quit();
    });
    poll.start(40);
    dialog.show();
    loop.exec();
    dialog.hide();
    try {
        future.get();
        return true;
    } catch (const Failure &f) {
        if (!stop) {
            auto detail =
                f.phase == Phase::Space
                    ? QObject::tr("Free up %1 MB and retry.").arg(QString::fromStdString(f.detail))
                    : QString::fromStdString(f.detail);
            QMessageBox message(parent);
            configureNotice(message, failure, detail);
            message.exec();
        }
        return false;
    }
}
} // namespace sa

namespace sa {
void configureNotice(QMessageBox &box, Notice kind, QString detail) {
    auto tr = [](const char *s) { return QCoreApplication::translate("Launcher", s); };
    box.setTextFormat(Qt::PlainText);
    box.setWindowTitle(tr("sa_modern Launcher"));
    box.setStandardButtons(QMessageBox::Ok);
    switch (kind) {
    case Notice::Generic:
        box.setText(tr("Operation stopped"));
        box.setInformativeText(
            tr("Check the selected folder and verified packages, then retry. %1").arg(detail));
        break;
    case Notice::MissingSource:
        box.setText(tr("Locate your game data"));
        box.setInformativeText(
            tr("No supported game found at %1. Choose a folder with the required PC files.")
                .arg(detail));
        box.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        box.button(QMessageBox::Ok)->setText(tr("Browse…"));
        break;
    case Notice::MigrationFailed:
        box.setText(tr("Storage unchanged"));
        box.setInformativeText(
            tr("The new copy could not be verified. Your portable setup is still active. %1")
                .arg(detail));
        break;
    case Notice::ConfirmShare:
        box.setText(tr("Export %1 archives?").arg(detail));
        box.setInformativeText(tr("Includes official packages, release details and checksums. "
                                  "Excludes game data, saves, settings and credentials."));
        box.setStandardButtons(QMessageBox::Ok | QMessageBox::Cancel);
        box.button(QMessageBox::Ok)->setText(tr("Export"));
        box.setDefaultButton(QMessageBox::Cancel);
        break;
    case Notice::Result:
        box.setText(tr("Archive transfer complete"));
        box.setInformativeText(detail);
        break;
    case Notice::Rejected:
        box.setText(tr("Archive rejected"));
        box.setInformativeText(
            tr("The file differs from the official checksum. It cannot be installed."));
        break;
    case Notice::Verified:
        box.setText(tr("Archive verified"));
        box.setInformativeText(
            tr("The file matches the independently supplied checksum. %1").arg(detail));
        break;
    case Notice::ExportFailed:
        box.setText(tr("Export stopped"));
        box.setInformativeText(
            tr("No portable copy was published. Check the destination and try again. %1")
                .arg(detail));
        break;
    }
}
} // namespace sa
