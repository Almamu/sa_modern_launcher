#include "session.hpp"
namespace sa {
bool Session::command(Command c) {
    if (closing || launched)
        return false;
    if (c == Command::Close) {
        closing = true;
        return true;
    }
    if (c == Command::Settings) {
        if (editing)
            return false;
        editing = true;
        ++current.attempt;
        return true;
    }
    if (editing != (c == Command::CancelSettings))
        return false;
    if (editing) {
        editing = false;
        current.phase = Phase::Idle;
        c = Command::Start;
    }
    if (c == Command::Start   ? current.phase != Phase::Idle
        : c == Command::Retry ? !current.retry()
                              : !current.play())
        return false;
    auto next = current.attempt + 1;
    current = {};
    current.attempt = next;
    current.phase = Phase::Checking;
    return true;
}
bool Session::accept(Snapshot s) {
    if (closing || launched || editing || current.retry() || s.attempt != current.attempt ||
        s.sequence <= current.sequence)
        return false;
    current = std::move(s);
    return true;
}
bool Session::consumeLaunch(uint64_t id) {
    if (id != current.attempt || closing || launched || editing || current.phase != Phase::Starting)
        return false;
    return launched = true;
}
} // namespace sa
namespace sa {
Phase decide(const LocalGame &g, const Release &r, bool play) {
    if (!play && !g.playable() && !version(r.tag))
        return Phase::Blocked;
    if (!g.playable())
        return g.blocker == Phase::Idle ? Phase::Invalid : g.blocker;
    if (play)
        return Phase::Starting;
    if (!version(r.tag))
        return Phase::Offline;
    if (!version(g.tag))
        return Phase::Unknown;
    if (version(g.tag) >= version(r.tag))
        return Phase::Starting;
    return r.assetId ? Phase::Download : Phase::Unsupported;
}
} // namespace sa
namespace sa {
Phase installDecision(bool managed, const LocalGame &local, const Release &remote) {
    if (managed)
        return decide(local, remote, false);
    if (!version(remote.tag))
        return Phase::Blocked;
    return remote.assetId ? Phase::Download : Phase::Unsupported;
}
} // namespace sa
namespace sa {
Phase repairDecision(bool playable, bool damaged, bool available) {
    if (available)
        return playable ? Phase::Idle : Phase::Installing;
    if (!playable)
        return Phase::UnsafeRepair;
    return damaged ? Phase::DamagedArchive : Phase::MissingArchive;
}
} // namespace sa
