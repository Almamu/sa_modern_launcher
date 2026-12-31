#pragma once
#include <string>
namespace sa {
inline std::string discGroup(std::string path) {
    if (path == "models/gta3.img" || path == "models/gta_int.img")
        return "map";
    if (path == "models/player.img" || path == "models/cutscene.img" || path == "data/plants.dat")
        return "independent";
    if (path.starts_with("data/maps/")) {
        auto leaf = path.substr(path.rfind('/') + 1);
        if (leaf == "audiozon.ipl" || leaf == "tunnels.ipl" ||
            (leaf.starts_with("occlu") && leaf.ends_with(".ipl")))
            return {};
        return "map";
    }
    return {};
}
inline bool compatible(const std::string &group, bool ps2map, bool ps2file) {
    return group == "independent" || (group == "map" ? ps2map == ps2file : !ps2file);
}
} // namespace sa
