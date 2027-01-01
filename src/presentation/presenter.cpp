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
        if (!s.runtime.empty())
            return {
                tr("Checking for updates…"),
                s.installed
                    ? tr("Installed · Checking the selected game folder and looking for releases.")
                    : tr("Portable · Checking the selected game folder and looking for releases.")};
        return {tr("Checking for updates…"), tr("Looking for the latest sa_modern release.")};
    case Starting:
        return {tr("Starting sa_modern…"), tr("Using game data in %1.").arg(folder)};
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
        if (s.local.empty())
            return {tr("Downloading %1").arg(QString::fromStdString(s.target)),
                    tr("Preparing to install sa_modern for the first time.")};
        return {tr("Downloading %1").arg(QString::fromStdString(s.target)),
                tr("Updating sa_modern from %1.").arg(QString::fromStdString(s.local))};
    case Installing:
        if (s.operation == Operation::Repair)
            return {tr("Repairing sa_modern…"),
                    tr("Restoring missing files from the verified package.")};
        return {tr("Installing %1…").arg(QString::fromStdString(s.target)),
                tr("The download is complete. Applying the update.")};
    case Verifying:
        return {tr("Verifying %1…").arg(QString::fromStdString(s.target)),
                tr("Checking sa_modern and your game data before launch.")};
    case Unsupported:
        return {tr("No compatible download"),
                tr("This release has no compatible build for %1. Try again when one is available.")
                    .arg(QSysInfo::productType())};
    case Stalled:
        return {tr("Download stopped"), tr("No data arrived for 30 seconds. Check your connection "
                                           "and retry. Your saved archives are unchanged.")};
    case Interrupted:
        return {tr("Download interrupted"),
                tr("Your game hasn’t changed. Check your connection and retry the update.")};
    case Integrity:
        if (s.local.empty())
            return {tr("Download verification failed"),
                    tr("The download didn’t match the release checksum. Retry to download a fresh "
                       "copy.")};
        return {tr("Update verification failed"),
                tr("The previous copy is intact. Retry to download a fresh copy.")};
    case Permission:
        if (!s.runtime.empty())
            return {tr("Can’t write to this folder"),
                    tr("Check write access to %1 and retry. Your game data stays in %2.")
                        .arg(QDir::toNativeSeparators(QString::fromStdString(s.runtime)), folder)};
        return {tr("Can’t write to this folder"),
                tr("Check your permissions for %1, then retry.").arg(folder)};
    case Space:
        if (!s.runtime.empty())
            folder = QDir::toNativeSeparators(QString::fromStdString(s.runtime));
        return {tr("Not enough space"),
                tr("Free up %1 on the drive containing %2, then retry.")
                    .arg(detail.isEmpty() ? tr("space") : detail + " MB", folder)};
    case Protected:
        if (!s.runtime.empty())
            return {tr("Installation stopped"),
                    tr("Installing would replace your changes to %1. Back up or move that file, "
                       "then retry.")
                        .arg(QDir::toNativeSeparators(QString::fromStdString(s.runtime) + "/" +
                                                      detail))};
        return {tr("Update stopped"), tr("A local change to %1 would be lost. Back it up and "
                                         "resolve the conflict before retrying.")
                                          .arg(detail)};
    case Unsafe:
        return {tr("Unsafe update blocked"),
                tr("The update contains an unsafe path. Wait for a corrected release.")};
    case InstallFailed:
        if (s.local.empty())
            return {tr("Couldn’t install sa_modern"), tr("Close any running game and retry.")};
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
    case LocalCheck:
        return {tr("Checking local files…"),
                tr("We couldn’t check for updates. Please wait while we verify your installation. "
                   "Play is unavailable until the check finishes.")};
    case MissingArchive:
        return {tr("Repair package missing"),
                s.lookupFailed
                    ? tr("We couldn’t check for updates. Your installed files passed verification. "
                         "Reconnect to retrieve the package or play this copy.")
                    : tr("Your installed files passed verification. Download the missing repair "
                         "package or play this copy.")};
    case DamagedArchive:
        return {
            tr("Repair package damaged"),
            s.lookupFailed
                ? tr("We couldn’t check for updates. Your installed files passed verification. "
                     "Reconnect to replace the damaged package or play this copy.")
                : tr("Your installed files passed verification. Download a verified replacement or "
                     "play this copy. The damaged file will be kept separately.")};
    case UnsafeRepair:
        if (!detail.isEmpty())
            return {tr("Repair needed"),
                    s.lookupFailed
                        ? tr("A required file is missing. We couldn’t check for updates. Import "
                             "the original package or reconnect and retry.")
                        : tr("A required file is missing. Download or import the original package "
                             "to repair this installation.")};
        return {tr("Can’t verify installation"),
                s.lookupFailed ? tr("We couldn’t check for updates or verify the installed files. "
                                    "Import the original package or reconnect and retry.")
                               : tr("We couldn’t verify the installed files. Download or import "
                                    "the original package to check them.")};
    case InstallingOffline:
        return {tr("Installing saved release %1…").arg(QString::fromStdString(s.target)),
                tr("We couldn’t check online. This is the newest compatible version saved here. "
                   "You can decide whether to play after installation.")};
    case OfflineInstall:
        return {tr("Installed %1 offline").arg(QString::fromStdString(s.local)),
                tr("We couldn’t check for a newer release. This copy is ready to play and may be "
                   "out of date.")};
    case NoPackage:
        return {tr("Installation needs a package"), tr("We couldn’t check for releases. Import a "
                                                       "verified archive or reconnect and retry.")};
    default:
        return {tr("Launch blocked"), detail};
    }
}
} // namespace sa
