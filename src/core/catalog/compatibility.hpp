#pragma once
#include "file_entry.hpp"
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

namespace sa {
inline AssetStatus assetStatus(bool readable, uint64_t size, bool pc, bool disc) {
    if (!readable || !size)
        return AssetStatus::Missing;
    if (pc && disc)
        return AssetStatus::Modified; // No edition-specific evidence.
    return pc ? AssetStatus::Clean : disc ? AssetStatus::Disc : AssetStatus::Modified;
}
struct MapEvidence {
    bool pc = false, disc = false;
    bool observe(AssetStatus status) {
        pc |= status == AssetStatus::Clean;
        disc |= status == AssetStatus::Disc;
        return status != AssetStatus::Missing && status != AssetStatus::Incompatible &&
               !(pc && disc);
    }
};
} // namespace sa
