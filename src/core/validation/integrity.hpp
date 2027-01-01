#pragma once
#include "core/inventory.hpp"
namespace sa {
inline bool matches(const Entry &e, uint64_t size, const std::string &digest) {
    return e.size == size && e.digest.size() == 64 && e.digest == digest;
}
} // namespace sa
namespace sa {
struct TrustReference {
    std::string identity, digest, inventoryDigest;
    bool valid() const {
        return !identity.empty() && digest.size() == 64 && inventoryDigest.size() == 64;
    }
};
} // namespace sa
namespace sa {
inline bool sameInventory(const Inventory &expected, const Inventory &actual) {
    if (expected.empty() || expected.size() != actual.size())
        return false;
    for (const auto &[path, record] : expected) {
        auto it = actual.find(path);
        if (it == actual.end() || !matches(record, it->second.size, it->second.digest) ||
            record.mode != it->second.mode || record.linkTarget != it->second.linkTarget ||
            record.executable != it->second.executable || record.required != it->second.required)
            return false;
    }
    return true;
}
} // namespace sa
