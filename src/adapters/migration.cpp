#include "transfer.hpp"
#include "platform/root.hpp"
namespace sa {
void migrate(const StoragePaths &from, const StoragePaths &to, const Preferences &prefs,
             const QList<SavedPackage> &packages, const std::atomic_bool &stop,
             std::function<void(int)> progress) {
    if (from.mode != StorageMode::Portable || to.mode != StorageMode::Installed ||
        from.runtime == to.runtime || from.archives == to.archives ||
        from.preferences == to.preferences)
        throw Failure{Phase::Unsafe};
    if (QFileInfo::exists(to.preferences + "/preferences.json") &&
        loadPreferences(to).source != prefs.source)
        throw Failure{Phase::Protected, "migration destination"};
    transferManaged(from, to, packages, stop, progress);
    if (stop)
        throw Failure{Phase::Interrupted};
    savePreferences(to, prefs);
    const auto saved = loadPreferences(to);
    if (saved.source != prefs.source || saved.gameVersion != prefs.gameVersion ||
        saved.versionReset || saved.options != prefs.options || saved.build != prefs.build || stop)
        throw Failure{Phase::Interrupted};
    if (!QDir().mkpath(from.preferences) || directoryIdentity(from.preferences).isEmpty())
        throw Failure{Phase::Permission};
    saveJson(from.preferences + "/mode.json", {{"installed", true}});
}
} // namespace sa
