#pragma once
#include "core/local_game.hpp"
#include "core/catalog/compatibility.hpp"
#include "integrity.hpp"
namespace sa {
inline bool useDisc(const std::string &group, bool map, bool exactDisc) {
    return exactDisc && compatible(group, map, true);
}
} // namespace sa
namespace sa {
inline bool eligible(const BaseSource &base) {
    MapEvidence map;
    if (base.identity.empty() || base.assets.empty())
        return false;
    for (const auto &asset : base.assets) {
        if (asset.status == AssetStatus::Missing || asset.status == AssetStatus::Incompatible)
            return false;
        if (asset.group == "map" && !map.observe(asset.status))
            return false;
        if (asset.status == AssetStatus::Disc && !compatible(asset.group, true, true))
            return false;
    }
    return true;
}
} // namespace sa
