#include "preferences.hpp"
#include "inspect.hpp"
#include "platform/root.hpp"
namespace sa {
QStringList compatibleBuilds() {
    QStringList builds{platform()};
#ifdef Q_OS_WIN
    if (platform() == "windows-x64")
        builds << "windows-x86";
#elif defined(Q_OS_MACOS)
    if (QSysInfo::currentCpuArchitecture() == "arm64")
        builds << "macos-arm64";
#endif
    return builds;
}
QStringList candidates(QString home, QString saved) {
    QStringList locations{saved, QDir::currentPath(), home, home + "/GTA San Andreas",
                          QDir::homePath() + "/Games/GTA San Andreas"};
    auto steam = "/steamapps/common/Grand Theft Auto San Andreas";
#ifdef Q_OS_WIN
    for (auto key :
         {"HKEY_LOCAL_MACHINE\\SOFTWARE\\Rockstar Games\\GTA San Andreas",
          "HKEY_LOCAL_MACHINE\\SOFTWARE\\WOW6432Node\\Rockstar Games\\GTA San Andreas"}) {
        auto path = QSettings(key, QSettings::NativeFormat).value("InstallFolder").toString();
        if (!path.isEmpty())
            locations << QDir::fromNativeSeparators(path);
    }
    auto dir = QSettings("HKEY_CURRENT_USER\\Software\\Valve\\Steam", QSettings::NativeFormat)
                   .value("SteamPath")
                   .toString();
    if (!dir.isEmpty())
        locations << dir + steam;
#elif defined(Q_OS_MACOS)
    locations << QDir::homePath() + "/Library/Application Support/Steam" + steam;
#else
    locations << QDir::homePath() + "/.local/share/Steam" + steam
              << QDir::homePath() + "/.steam/steam" + steam;
#endif
    QStringList matches;
    QSet<QString> seen;
    for (auto path : locations) {
        if (path.isEmpty())
            continue;
        path = QFileInfo(path).canonicalFilePath();
        auto id = directoryIdentity(path);
        if (id.isEmpty() || seen.contains(id))
            continue;
        seen.insert(id);
        bool valid = true;
        for (auto leaf : {"data/gta.dat", "models/gta3.img", "models/gta_int.img"}) {
            QFileInfo info(path + "/" + leaf);
            if (!info.isFile() || !info.isReadable() || info.size() == 0 || !directPath(info))
                valid = false;
        }
        if (valid)
            matches << path;
    }
    return matches;
}
} // namespace sa
