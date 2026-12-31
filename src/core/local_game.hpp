#pragma once
#include "events.hpp"
namespace sa {
struct LocalGame {
    std::string executable, platform, tag, problem, fingerprint;
    Phase blocker = Phase::Idle;
    bool playable() const { return blocker == Phase::Idle && !fingerprint.empty(); }
};
} // namespace sa
