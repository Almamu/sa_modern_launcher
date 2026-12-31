#include "view_model.hpp"
#include <QCoreApplication>
#include <QDir>
namespace sa {
View present(const Snapshot &s) {
    auto folder = QDir::toNativeSeparators(QString::fromStdString(s.folder)),
         detail = QString::fromStdString(s.detail);
    using enum Phase;
    auto tr = [](const char *msg) { return QCoreApplication::translate("Launcher", msg); };
    switch (s.phase) {
    case Checking:
        return {tr("Checking for updates…"), tr("Looking for the latest sa_modern release.")};
    case Starting:
        return {tr("Starting sa_modern…"), tr("Opening the game in %1.").arg(folder)};
    case Invalid:
        return {
            tr("Game files missing"),
            tr("Restore the supported game files in %1 and retry. Check %2.").arg(folder, detail)};
    case Conflict:
        return {tr("Launch blocked"),
                tr("Resolve the conflict with %1 in %2 and retry.").arg(detail, folder)};
    case LaunchFailed:
        return {
            tr("Couldn’t start sa_modern"),
            tr("Check that you have permission to run the game in %1, then retry.").arg(folder)};
    case Download:
    case Streaming:
        return {tr("Downloading %1").arg(QString::fromStdString(s.target)),
                tr("Updating sa_modern from %1.").arg(QString::fromStdString(s.local))};
    case Installing:
        return {tr("Installing %1…").arg(QString::fromStdString(s.target)),
                tr("The download is complete. Applying the update.")};
    case Verifying:
        return {tr("Verifying %1…").arg(QString::fromStdString(s.target)),
                tr("Checking the installed files before launch.")};
    case Unsupported:
        return {tr("No compatible download"),
                tr("This release has no compatible build for %1. Try again when one is available.")
                    .arg(QSysInfo::productType())};
    case Interrupted:
        return {tr("Download interrupted"),
                tr("Your game hasn’t changed. Check your connection and retry the update.")};
    case Integrity:
        return {tr("Update verification failed"),
                tr("The previous copy is intact. Retry to download a fresh copy.")};
    case Permission:
        return {tr("Can’t write to this folder"),
                tr("Check your permissions for %1, then retry.").arg(folder)};
    case Space:
        return {tr("Not enough space"),
                tr("Free up %1 on the drive containing %2, then retry.")
                    .arg(detail.isEmpty() ? tr("space") : detail + " MB", folder)};
    case Protected:
        return {tr("Update stopped"), tr("A local change to %1 would be lost. Back it up and "
                                         "resolve the conflict before retrying.")
                                          .arg(detail)};
    case Unsafe:
        return {tr("Unsafe update blocked"),
                tr("The update contains an unsafe path. Wait for a corrected release.")};
    case InstallFailed:
        return {tr("Couldn’t install the update"),
                tr("Your previous copy is intact. Close any running game and retry.")};
    case Restoring:
        return {tr("Restoring the previous version…"),
                tr("An earlier update was interrupted. We’ll check for updates after recovery.")};
    case Locked:
        return {tr("Couldn’t restore the game"),
                tr("Some files are still in use. Close the game and retry recovery.")};
    case Busy:
        return {tr("Another launcher is running"),
                tr("Another launcher is using %1. Wait for it to finish, then retry.").arg(folder)};
    case RecoveryFailed:
        return {tr("Couldn’t verify recovery"),
                tr("Keep the files in %1. Check your backup before retrying recovery.")
                    .arg(QDir::toNativeSeparators(folder + "/.sa_modern_launcher"))};
    case Offline:
        return {tr("Couldn’t check for updates"), tr("The release service is unreachable. Your "
                                                     "copy is playable but may be out of date.")};
    case Unknown:
        return {tr("Installed version unknown"), tr("We couldn’t read the local version. You can "
                                                    "play this copy, but it may be out of date.")};
    case Blocked:
        return {
            tr("Couldn’t check for updates"),
            tr("Check %1 in %2. Restore the required files before retrying.").arg(detail, folder)};
    case Timeout:
        return {
            tr("Game check timed out"),
            tr("We couldn’t finish checking the files in %1. Retry before playing.").arg(folder)};
    default:
        return {tr("Launch blocked"), detail};
    }
}
} // namespace sa
