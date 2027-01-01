#pragma once
#include <set>
#include <vector>
#include <algorithm>
#include <string>
namespace sa {
enum class Distribution { Portable, Installed, PackageManaged };
enum class StorageMode { Portable, Installed };
struct StorageProfile {
    Distribution distribution = Distribution::Portable;
    StorageMode mode = StorageMode::Portable;
    std::string installationId, stateRoot, configRoot, archiveRoot, runtimeRoot;
    bool managedUpdates() const { return distribution == Distribution::PackageManaged; }
};
struct Preferences {
    std::string source, portableGame = "Game", build;
    enum class Options { Default, Windowed } options = Options::Default;
    unsigned revision = 0;
    std::string gameVersion; // Empty selects Latest stable.
    bool versionReset = false, versionSaveFailed = false; // Transient notices.
};
} // namespace sa
namespace sa {
inline std::string selectSource(const std::string &saved,
                                const std::vector<std::string> &candidates) {
    std::set<std::string> unique(candidates.begin(), candidates.end());
    if (!saved.empty())
        return unique.contains(saved) ? saved : std::string{};
    return unique.size() == 1 ? *unique.begin() : std::string{};
}
inline bool validGameSubdir(std::string name) {
    if (name.empty() || name.front() == '.' || name.find_first_of("/\\:") != std::string::npos ||
        name.back() == ' ' || name.back() == '.')
        return false;
    for (auto &c : name)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return name != "archives" && name != "cache" && name != "state";
}
} // namespace sa
