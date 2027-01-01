#include "preferences.hpp"
#include "io.hpp"
#include "platform/root.hpp"
namespace sa {
static QString settingsFile(const StoragePaths &paths) {
    return paths.preferences + "/preferences.json";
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
    auto path = settingsFile(paths);
    if (!QFileInfo::exists(path))
        return p;
    auto obj = readJson(path);
    if (obj["schema"] != 1)
        throw Failure{Phase::Invalid, "preferences"};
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
    if (!QDir().mkpath(paths.preferences) || directoryIdentity(paths.preferences).isEmpty())
        throw Failure{Phase::Permission};
    QJsonObject obj{{"schema", 1},
                    {"source", q(p.source)},
                    {"build", q(p.build)},
                    {"windowed", p.options == Preferences::Options::Windowed}};
    if (paths.mode == StorageMode::Portable)
        obj["game"] = q(p.portableGame);
    saveJson(settingsFile(paths), obj);
}
} // namespace sa
