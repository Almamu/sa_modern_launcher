#include "session.hpp"
namespace sa {
bool Session::command(Command c) {
    if (closing || launched)
        return false;
    if (c == Command::Close) {
        closing = true;
        return true;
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
    if (closing || launched || current.retry() || s.attempt != current.attempt ||
        s.sequence <= current.sequence)
        return false;
    current = std::move(s);
    return true;
}
bool Session::consumeLaunch(uint64_t id) {
    if (id != current.attempt || closing || launched || current.phase != Phase::Starting)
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
