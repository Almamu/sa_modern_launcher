#pragma once
#include "home.hpp"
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
    Stalled,
    InstallingOffline,
    LocalCheck,
    MissingArchive,
    DamagedArchive,
    UnsafeRepair,
    OfflineInstall,
    NoPackage,
    Done,
    Ready,
    Cancelled,
    Closing,
    ConfirmAssets,
    Changed
};
enum class Command {
    Start,
    Retry,
    Play,
    Close,
    Settings,
    CancelSettings,
    Import,
    Refresh,
    Select,
    RetryNotes,
    PlayOffline,
    RetryAttempt,
    Cancel,
    Continue
};
enum class Operation {
    Inspect,
    Recover,
    Lookup,
    ValidateSource,
    Install,
    Update,
    Repair,
    Verify,
    Launch,
    Transfer
};
struct Snapshot {
    Phase phase = Phase::Idle;
    uint64_t attempt = 0, sequence = 0, received = 0, total = 0;
    std::string folder, detail, local, target;
    Operation operation = Operation::Inspect;
    std::string runtime, source, archives, build;
    bool lookupFailed = false;
    bool installed = false;
    std::shared_ptr<const Home> home;
    bool retry() const {
        return phase >= Phase::Offline && phase < Phase::Done && phase != Phase::Restoring &&
               phase != Phase::LocalCheck && phase != Phase::InstallingOffline;
    }
    bool play() const {
        return phase == Phase::Offline || phase == Phase::Unknown ||
               phase == Phase::MissingArchive || phase == Phase::DamagedArchive ||
               phase == Phase::OfflineInstall;
    }
};
struct Failure {
    Phase phase;
    std::string detail = {};
};
} // namespace sa
