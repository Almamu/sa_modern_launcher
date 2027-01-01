#pragma once
#include "catalog/file_entry.hpp"
#include <vector>
#include "events.hpp"
namespace sa {
struct BaseSource {
    std::string path, identity, edition;
    std::vector<Observation> assets;
};
struct LocalGame {
    std::string executable, platform, tag, problem, fingerprint;
    Phase blocker = Phase::Idle;
    bool playable() const { return blocker == Phase::Idle && !fingerprint.empty(); }
};
} // namespace sa
