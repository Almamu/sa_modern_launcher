#pragma once
#include "core/inventory.hpp"
namespace sa {
inline bool matches(const Entry &e, uint64_t size, const std::string &digest) {
    return e.size == size && e.digest.size() == 64 && e.digest == digest;
}
} // namespace sa
