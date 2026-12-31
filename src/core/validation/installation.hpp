#pragma once
#include "core/catalog/compatibility.hpp"
#include "integrity.hpp"
namespace sa {
inline bool useDisc(const std::string &group, bool map, bool exactDisc) {
    return exactDisc && compatible(group, map, true);
}
} // namespace sa
