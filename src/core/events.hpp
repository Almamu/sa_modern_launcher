#pragma once
#include <cstdint>
#include <string>
namespace sa {
enum class Phase {
    Idle,
    Checking,
    Download,
    Streaming,
    Installing,
    Verifying,
    Starting,
    Offline,
    Unknown,
    Blocked,
    Invalid,
    Unsupported,
    Interrupted,
    Integrity,
    Permission,
    Space,
    Protected,
    Unsafe,
    InstallFailed,
    LaunchFailed,
    Restoring,
    Locked,
    Conflict,
    Timeout,
    Busy,
    RecoveryFailed,
    Done
};
enum class Command { Start, Retry, Play, Close };
struct Snapshot {
    Phase phase = Phase::Idle;
    uint64_t attempt = 0, sequence = 0, received = 0, total = 0;
    std::string folder, detail, local, target;
    bool retry() const {
        return phase >= Phase::Offline && phase < Phase::Done && phase != Phase::Restoring;
    }
    bool play() const { return phase == Phase::Offline || phase == Phase::Unknown; }
};
struct Failure {
    Phase phase;
    std::string detail = {};
};
} // namespace sa
