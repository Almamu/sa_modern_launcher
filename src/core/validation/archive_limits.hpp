#pragma once
#include <cstdint>
namespace sa {
struct ArchiveLimits {
    static constexpr int maxEntries = 100000;
    static constexpr int64_t maxFile = 2LL << 30;
    static constexpr int64_t maxTotal = 8LL << 30;
    int count = 0;
    int64_t expanded = 0;
    bool entry() { return ++count <= maxEntries; }
    bool reserve(int64_t bytes) {
        if (bytes < 0 || bytes > maxFile || bytes > maxTotal - expanded)
            return false;
        expanded += bytes;
        return true;
    }
};
} // namespace sa
