#include "view_model.hpp"
#include <QDate>
#include <QLocale>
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

namespace sa {
namespace {
QString tr(const char *text) {
    return QCoreApplication::translate("Home", text);
}
QString string(const std::string &text) {
    return QString::fromStdString(text);
}
QString bytes(uint64_t value) {
    return QLocale().formattedDataSize(value, 1, QLocale::DataSizeSIFormat);
}
QString published(const Candidate &candidate, const char *format = "d MMMM yyyy") {
    if (!candidate.notes)
        return {};
    return QLocale().toString(
        QDate::fromString(string(candidate.notes->published).left(10), Qt::ISODate), format);
}
void releaseNotes(HomeView &v, const Candidate &candidate) {
    v.date = tr("Game changelog");
    auto date = published(candidate);
    if (!date.isEmpty())
        v.date += " · " + date;
    auto notes = candidate.notes;
    if (!notes || notes->status == NotesStatus::Loading) {
        v.notes.push_back({NoteBlock::Paragraph, tr("Loading release notes…")});
        return;
    }
    if (notes->status == NotesStatus::Failed) {
        v.notes.push_back({NoteBlock::Paragraph, tr("Could not load the release notes.")});
        v.notesAction = {Command::RetryNotes, tr("Retry notes")};
        return;
    }
    if (notes->status == NotesStatus::Cached)
        v.date += " · " + tr("Cached");
    if (notes->status == NotesStatus::Empty || notes->body.empty()) {
        v.notes.push_back(
            {NoteBlock::Paragraph, tr("No release notes were published for this version.")});
        return;
    }
    // Parse only line markers. All remote content stays inert, including HTML and image URLs.
    for (auto line : string(notes->body).split('\n')) {
        auto kind = NoteBlock::Paragraph;
        line = line.trimmed();
        if (line.startsWith('#')) {
            auto end = line.indexOf(' ');
            if (end > 0 && end <= 6 && line.first(end) == QString(end, '#')) {
                kind = NoteBlock::Heading;
                line.remove(0, end + 1);
            }
        } else if (line.startsWith("- ") || line.startsWith("* ") || line.startsWith("+ ")) {
            kind = NoteBlock::Item;
            line.remove(0, 2);
        }
        v.notes.push_back({kind, line});
    }
}
} // namespace

HomeView presentHome(const Snapshot &s) {
    using enum Phase;
    HomeView v;
    const auto &h = *s.home;
    const auto &candidate = h.target;
    const auto local = string(s.local);
    const auto tag = string(s.target.empty() ? h.choice.tag : s.target);
    const auto mode = h.managedUpdates ? tr("Package-managed")
                      : s.installed    ? tr("Installed mode")
                                       : tr("Portable");
    v.installation =
        (local.isEmpty() ? tr("Not installed") : tr("Installed %1").arg(local)) + "   ·   " + mode;
    v.version = h.choice.tag.empty() ? tr("Latest stable") : string(h.choice.tag);
    if (h.choice.tag.empty() && !tag.isEmpty())
        v.version += " · " + tag;
    v.game = tag.isEmpty() ? tr("sa_modern") : tr("sa_modern %1").arg(tag);
    v.primary = {Command::Play, tr("Play"), false};
    if (s.phase == Checking && !h.pending) {
        v.selectable = false;
        v.version = tr("Checking…");
        v.date = tr("Game changelog");
        v.game = tr("Looking for releases…");
        v.notes.push_back({NoteBlock::Paragraph, tr("Your installed game will stay unchanged.")});
        v.headline = tr("Checking for releases…");
        v.detail = tr("Looking for compatible game versions.");
        return v;
    }
    if (s.phase == Changed || candidate.release.tag.empty()) {
        v.date = tr("Game changelog");
        v.notes.push_back({NoteBlock::Paragraph, tr("Refresh to check available releases.")});
    } else {
        releaseNotes(v, candidate);
    }
    const auto size = candidate.release.size;
    const bool offline = h.offline || s.lookupFailed;
    const bool down = version(s.target) && version(s.target) < version(s.local);
    auto retry = HomeAction{h.retryAttempt ? Command::RetryAttempt : Command::Refresh, tr("Retry")};
    const auto settings = HomeAction{Command::Settings, tr("Settings")};
    const auto import = HomeAction{Command::Import, tr("Import archive…")};
    if (offline && (!candidate.notes || candidate.notes->status == NotesStatus::Failed)) {
        v.notes = {{NoteBlock::Paragraph, tr("No cached notes for this version.")}};
        v.notesAction = {};
    }
    const auto amount = size ? " · " + bytes(size) : QString{};
    const auto latest = h.choice.tag.empty() ? tag : QString{};
    v.versions.push_back({{}, tr("Latest stable"), latest, h.choice.tag.empty()});
    for (const auto &row : h.rows) {
        QString availability = row.installed      ? tr("Installed")
                               : row.saved        ? tr("Saved archive")
                               : row.release.size ? tr("Download · %1").arg(bytes(row.release.size))
                                                  : tr("Download");
        if (!h.copies.empty() && row.release.tag == s.target)
            availability = tr("Choose copy");
        v.versions.push_back({{row.release.tag, {}},
                              string(row.release.tag),
                              availability,
                              h.choice.tag == row.release.tag});
    }
    if (!h.choice.tag.empty() && std::none_of(v.versions.begin(), v.versions.end(),
                                              [](const HomeRow &row) { return row.selected; }))
        v.versions.push_back({h.choice, string(h.choice.tag), tr("Unavailable"), true});
    for (const auto &copy : h.copies) {
        auto digest = string(copy.release.digest).section(':', -1);
        int length = 8;
        // Nearby digests may share their first eight digits. Extend until unambiguous.
        for (auto &other : h.copies) {
            if (other.release.digest == copy.release.digest)
                continue;
            const auto key = string(other.release.digest).section(':', -1);
            while (length < digest.size() && digest.left(length) == key.left(length))
                ++length;
        }
        auto label = copy.installed      ? tr("Saved · Installed")
                     : copy.saved        ? tr("Saved archive")
                     : copy.release.size ? tr("Replacement · %1").arg(bytes(copy.release.size))
                                         : tr("Replacement");
        auto date = published(copy, "d MMM");
        auto info = (date.isEmpty() ? QString{} : date + " · ") + digest.left(length);
        v.copies.push_back({{h.choice.tag, copy.release.digest},
                            label,
                            info,
                            h.choice.digest == copy.release.digest});
    }
    if (s.phase == Changed) {
        v.copies.clear();
        v.notesAction = {};
    }
    if (s.phase == Closing || s.phase == Restoring) {
        v.selectable = v.settings = false;
        v.primary.text = tr("Please wait");
        v.notesAction = {};
        v.headline = s.phase == Closing ? tr("Finishing file changes before closing…")
                                        : tr("Recovering the installation…");
        v.detail = tr("The game will not start. Keep the drive connected.");
        return v;
    }
    const bool transfer = s.phase == Download || s.phase == Streaming;
    if (transfer || s.phase == Verifying || s.phase == Installing || s.phase == Starting) {
        v.selectable = v.settings = false;
        v.primary.text = tr("Please wait");
        v.notesAction = {};
        if (transfer || s.phase == Verifying)
            v.secondary = {Command::Cancel, tr("Cancel")};
        if (transfer) {
            v.headline = tr("Downloading %1").arg(tag);
            v.detail = tr("%1 received").arg(bytes(s.received));
            v.percent = -1;
            if (s.total) {
                v.percent = int(100.0 * std::min(s.received, s.total) / s.total);
                v.headline += tr(" · %1%").arg(*v.percent);
                v.detail = tr("%1 of %2").arg(bytes(s.received), bytes(s.total));
            }
        } else if (s.phase == Verifying) {
            v.headline = tr("Verifying %1…").arg(tag);
            v.detail = tr("Checking the downloaded archive.");
            v.percent = -1;
        } else if (s.phase == Installing) {
            v.headline = tr("Preparing %1…").arg(tag);
            v.detail = tr("Keep the launcher open until preparation finishes.");
            v.percent = -1;
        } else {
            v.headline = tr("Starting %1…").arg(tag);
            v.detail = tr("The game will open in a separate window.");
        }
        return v;
    }
    v.primary.enabled = (s.phase == Ready || s.phase == Cancelled) && h.playable();
    if (offline) {
        v.secondary = retry;
        if (h.playable() || h.pending) {
            v.primary.command = Command::PlayOffline;
            v.primary.text = tr("Play offline");
        }
    }
    if (s.phase == ConfirmAssets) {
        v.severity = HomeView::Warning;
        v.headline = tr("Some game files have changed");
        v.detail = tr("Mods may affect play. Continue with these files or review Settings.");
        v.primary = {Command::Continue, tr("Continue"), h.playable()};
        v.secondary = settings;
        if (offline)
            v.detail += tr(" Offline · Cannot check for updates.");
        return v;
    }
    if (s.retry() || s.phase == Changed) {
        auto error = present(s);
        v.severity = HomeView::Error;
        v.headline = error.title;
        v.detail = error.body;
        v.secondary = retry;
        const auto installed = local.isEmpty() ? tr("The game is not installed.")
                                               : tr("%1 is still installed.").arg(local);
        switch (s.phase) {
        case Invalid:
            v.severity = HomeView::Warning;
            v.headline = tr("Game data folder unavailable");
            v.detail = tr("Reconnect the drive or select a folder in Settings.");
            if (!s.detail.empty())
                v.detail += " " + string(s.detail);
            v.secondary = settings;
            break;
        case Changed:
            v.severity = HomeView::Warning;
            v.headline = tr("The selected release or installation changed");
            v.detail = tr("Refresh the available versions and review your choice before playing.");
            break;
        case Integrity:
            v.headline = tr("Verification failed for %1").arg(tag);
            v.detail = tr("File rejected. %1 Check the package and retry.").arg(installed);
            break;
        case Space:
            v.headline = tr("More space needed for %1").arg(tag);
            v.detail =
                (s.detail.empty() ? tr("Free up space and retry.")
                                  : tr("Free another %1 MB, then retry.").arg(string(s.detail))) +
                " " + installed;
            break;
        case LaunchFailed:
            v.headline = tr("%1 could not start").arg(tag);
            v.detail = tr("Files are installed. Check Settings or try again.");
            break;
        case Interrupted:
        case Timeout:
        case Stalled:
            v.headline = tr("Download interrupted · %1").arg(tag);
            v.detail = installed + " " + tr("Check your connection and retry.");
            break;
        case UnsafeRepair:
        case NoPackage:
            v.notesAction = import;
            break;
        default:
            break;
        }
        if (offline)
            v.detail += tr(" Offline · Cannot check for updates.");
        if (down)
            v.detail += tr(" Switching from %1 to %2.").arg(local, tag);
        if (!h.copies.empty())
            v.detail += tr(" This release was republished.");
        return v;
    }
    if (h.pending || s.phase == LocalCheck) {
        v.headline =
            tag.isEmpty() ? tr("Checking saved releases…") : tr("Checking saved %1…").arg(tag);
        v.detail = tr("Play will be available after verification.");
        if (offline)
            v.detail.prepend(tr("Offline · "));
        v.secondary = {};
        return v;
    }
    v.severity = HomeView::Warning;
    if (candidate.release.tag.empty() && !h.pending) {
        v.headline = tag.isEmpty() ? tr("No compatible version") : tr("%1 is unavailable").arg(tag);
        v.detail = h.rows.empty() ? tr("Check your build in Settings or retry the release check.")
                                  : tr("Choose another version for this build.");
        if (h.rows.empty())
            v.secondary = retry;
        v.notes = {
            {NoteBlock::Paragraph, tr("No compatible build is available for this selection.")}};
        if (offline) {
            v.headline = tag.isEmpty() ? tr("Offline · No verified release available")
                                       : tr("%1 is unavailable offline").arg(tag);
            v.detail = tr("No verified copy. Reconnect and retry, import an archive or choose "
                          "another version.");
            v.notes = {{NoteBlock::Paragraph, tr("No cached notes for this version.")}};
            v.notesAction = import;
        }
    } else if (!h.copies.empty()) {
        if (h.choice.digest.empty()) {
            v.headline = tr("%1 was republished").arg(tag);
            v.detail = tr("Choose which copy to play. Your saved archive will be kept.");
        } else if (candidate.download()) {
            v.headline = tr("Using the replacement · %1").arg(tag);
            v.detail = size
                           ? tr("Play downloads and verifies %1. Your saved copy stays available.")
                                 .arg(bytes(size))
                           : tr("Play downloads the replacement. Your saved copy stays available.");
        } else {
            v.headline = tr("Using the saved copy · %1").arg(tag);
            v.detail = tr("No download needed. Other copies remain available.");
        }
        if (down)
            v.detail += tr(" Switching from %1 to %2.").arg(local, tag);
        if (offline)
            v.detail += tr(" Offline · Cannot check for updates.");
    } else if (down) {
        if (candidate.download()) {
            v.headline = tr("Switch from %1 to %2").arg(local, tag);
            v.detail = size ? tr("Play will download %1 and replace your newer installation.")
                                  .arg(bytes(size))
                            : tr("Play will download and replace your newer installation.");
        } else {
            v.headline = tr("Switch to an older version");
            v.detail = tr("Play will replace %1 with saved %2.").arg(local, tag);
        }
        if (offline) {
            v.headline = tr("Switch from %1 to %2").arg(local, tag);
            v.detail = tr("Offline · Cannot check for updates. Play offline uses the saved copy.");
        }
    } else if (offline) {
        v.headline = tr("Offline · Cannot check for updates");
        v.detail = candidate.installed ? tr("Play offline will use installed %1.").arg(tag)
                                       : tr("Play offline will use saved %1.").arg(tag);
    } else if (h.choice.tag.empty() && version(h.published) &&
               version(s.local) > version(h.published)) {
        v.headline = tr("Your installed version is newer");
        v.detail = tr("Latest published is %1. Play keeps %2. Select %1 to switch.")
                       .arg(string(h.published), local);
        v.severity = HomeView::Warning;
    } else if (candidate.download()) {
        v.severity = HomeView::Normal;
        v.headline = tr("Download required") + amount;
        v.detail = local.isEmpty() ? tr("Play will install %1 and start the game.").arg(tag)
                                   : tr("Play will update %1 to %2.").arg(local, tag);
    } else {
        v.severity = HomeView::Normal;
        v.headline = tr("Ready to play");
        v.detail = candidate.installed ? tr("%1 is installed. No download needed.").arg(tag)
                                       : tr("Play will use saved %1. No download needed.").arg(tag);
    }
    if (s.phase == Cancelled) {
        if (v.severity == HomeView::Normal) {
            v.headline = tr("Preparation cancelled");
            v.detail = local.isEmpty() ? tr("Play to try again.")
                                       : tr("%1 is still installed. Play to try again.").arg(local);
        } else
            v.detail += tr(" Preparation cancelled.");
    }
    if (h.reset || h.saveFailed) {
        const auto warning = h.saveFailed
                                 ? tr("Couldn’t save the version. Previous choice retained.")
                                 : tr("Version reset to Latest stable");
        if (v.severity == HomeView::Normal) {
            v.detail = v.headline + ". " + v.detail;
            v.headline = warning;
            v.severity = HomeView::Warning;
        } else
            v.detail += " " + warning;
    }
    return v;
}
} // namespace sa
