#include "storage.hpp"
#include "core/events.hpp"
#include <QCoreApplication>
#include <QDir>
#include <QStandardPaths>
namespace sa {
Distribution distribution() { return Distribution::SA_DISTRIBUTION; }
StoragePaths resolveStorage(Distribution variant, QString home, QString config, QString data,
                            QString cache) {
    home = QDir::cleanPath(home);
    if (home.endsWith(".app/Contents/MacOS"))
        home = QDir::cleanPath(home + "/../../..");
    const bool portable = variant == Distribution::Portable;
    if (portable) {
        data = home;
        config = home + "/.sa_modern_launcher";
        cache = config + "/cache";
    }
    for (auto path : {home, data, config, cache})
        if (!QDir::isAbsolutePath(path))
            throw Failure{Phase::Invalid};
    return {home,
            config,
            data + "/Game/Runtime",
            data + "/Archives",
            cache,
            variant == Distribution::PackageManaged,
            portable ? StorageMode::Portable : StorageMode::Installed};
}
StoragePaths nativeStorage() {
    using P = QStandardPaths;
    return resolveStorage(distribution(), QCoreApplication::applicationDirPath(),
                          P::writableLocation(P::AppConfigLocation),
                          P::writableLocation(P::AppLocalDataLocation),
                          P::writableLocation(P::CacheLocation));
}
} // namespace sa
