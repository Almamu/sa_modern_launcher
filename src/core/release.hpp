#pragma once
#include <array>
#include <cstdint>
#include <optional>
#include <string>
namespace sa {
using Version = std::array<unsigned, 3>;
std::optional<Version> version(std::string tag);
struct Release {
    std::string tag, asset, digest;
    uint64_t id = 0, assetId = 0, size = 0, checksumsId = 0;
    std::string platform;
    std::optional<Version> numeric() const { return version(tag); }
};
} // namespace sa
