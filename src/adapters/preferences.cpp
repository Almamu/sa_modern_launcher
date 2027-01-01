#include "preferences.hpp"
#include "io.hpp"
#include "platform/root.hpp"
namespace sa {
static QString settingsFile(const StoragePaths &paths) {
    return paths.preferences + "/preferences.json";
}
static QJsonObject settingsObject(const StoragePaths &paths) {
    auto file = settingsFile(paths);
    if (QFileInfo(file).isSymLink())
        throw Failure{Phase::Unsafe};
    if (!QFileInfo::exists(file))
        return {{"schema", 1}};
    auto obj = readJson(file);
    if (obj["schema"] != 1)
        throw Failure{Phase::Invalid, "preferences"};
    return obj;
}
static void setChoice(QJsonObject &obj, const std::string &tag) {
    if (tag.empty())
        obj.remove("gameVersion");
    else if (version(tag))
        obj["gameVersion"] = q(tag);
    else
        throw Failure{Phase::Invalid, "gameVersion"};
}
// All preference writers read the latest complete object inside the same critical section.
static void editSettings(const StoragePaths &paths, const std::function<void(QJsonObject &)> &edit) {
    static QMutex mutex;
    QMutexLocker guard(&mutex);
    if (!QDir().mkpath(paths.preferences) || directoryIdentity(paths.preferences).isEmpty())
        throw Failure{Phase::Permission};
    Lock lock(paths.preferences);
    auto obj = settingsObject(paths);
    edit(obj);
    saveJson(settingsFile(paths), obj);
}
void saveChoice(const StoragePaths &paths, const std::string &tag) {
    editSettings(paths, [&](QJsonObject &obj) { setChoice(obj, tag); });
}
StoragePaths installedStorage() {
    using P = QStandardPaths;
    return resolveStorage(Distribution::Installed, QCoreApplication::applicationDirPath(),
                          P::writableLocation(P::AppConfigLocation),
                          P::writableLocation(P::AppLocalDataLocation),
                          P::writableLocation(P::CacheLocation));
}
bool switched(const StoragePaths &paths) {
    return paths.mode == StorageMode::Portable &&
           readJson(paths.preferences + "/mode.json")["installed"].toBool();
}
StoragePaths configuredPaths(StoragePaths paths, const Preferences &p) {
    if (!p.build.empty() && !compatibleBuilds().contains(q(p.build)))
        throw Failure{Phase::Unsupported};
    if (paths.mode == StorageMode::Portable) {
        if (!validGameSubdir(p.portableGame) || !safeName(q(p.portableGame)))
            throw Failure{Phase::Unsafe};
        paths.runtime = paths.home + "/" + q(p.portableGame) + "/Runtime";
    }
    return paths;
}
Preferences loadPreferences(const StoragePaths &paths) {
    Preferences p;
    auto obj = settingsObject(paths);
    if (obj.contains("gameVersion")) {
        auto tag = obj.value("gameVersion").toString().toStdString();
        if (version(tag))
            p.gameVersion = tag;
        else {
            p.versionReset = true;
            try {
                editSettings(paths, [&](QJsonObject &current) {
                    if (current.value("gameVersion") == obj.value("gameVersion"))
                        current.remove("gameVersion");
                });
            } catch (const Failure &) {
                // Still show the reset notice if the preferences are read-only.
                p.versionSaveFailed = true;
            }
        }
    }
    p.source = obj["source"].toString().toStdString();
    p.build = obj["build"].toString().toStdString();
    if (paths.mode == StorageMode::Portable)
        p.portableGame = obj["game"].toString("Game").toStdString();
    if (obj["windowed"].toBool())
        p.options = Preferences::Options::Windowed;
    configuredPaths(paths, p);
    return p;
}
void savePreferences(const StoragePaths &paths, const Preferences &p) {
    auto resolved = configuredPaths(paths, p);
    if (!p.source.empty()) {
        QString source = q(p.source);
        if (directoryIdentity(source).isEmpty() || source == resolved.runtime ||
            source == paths.archives || source.startsWith(resolved.runtime + "/") ||
            source.startsWith(paths.archives + "/"))
            throw Failure{Phase::Invalid, p.source};
    }
    editSettings(paths, [&](QJsonObject &obj) {
        obj["source"] = q(p.source);
        obj["build"] = q(p.build);
        obj["windowed"] = p.options == Preferences::Options::Windowed;
        if (paths.mode == StorageMode::Portable)
            obj["game"] = q(p.portableGame);
        setChoice(obj, p.gameVersion);
    });
}
} // namespace sa
