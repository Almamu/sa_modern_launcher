#pragma once
#include "core/inventory.hpp"
namespace sa {
enum class Policy { Copy, Validate, Preserve, Exclude };
struct FileEntry {
    std::string source, destination, group;
    Entry expected;
    Policy policy;
};
} // namespace sa
