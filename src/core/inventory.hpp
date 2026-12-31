#pragma once
#include <cstdint>
#include <map>
#include <string>
namespace sa {
struct Entry {
    std::string digest;
    uint64_t size = 0;
    bool executable = false, required = true;
};
using Inventory = std::map<std::string, Entry>;
struct Receipt {
    unsigned schema;
    std::string tag, platform, archive;
    Inventory files;
};
} // namespace sa
