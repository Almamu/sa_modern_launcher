#pragma once
#include "core/inventory.hpp"
namespace sa {
enum class Policy { Validate, Preserve, Exclude };
enum class AssetStatus { Missing, Clean, Disc, Modified, Incompatible };
struct Observation {
    std::string path, group;
    AssetStatus status = AssetStatus::Missing;
};
struct FileEntry {
    std::string source, destination, group;
    Entry expected;
    Policy policy;
};
} // namespace sa
