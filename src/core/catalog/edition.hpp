#pragma once
#include "file_entry.hpp"
#include <vector>
namespace sa {
struct Edition {
    std::string id, base;
    std::vector<FileEntry> entries;
};
} // namespace sa
