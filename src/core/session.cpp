#include "session.hpp"
namespace sa {
bool Session::command(Command c) {
    if (closing || launched)
        return false;
    if (c == Command::Close) {
        authorized = false;
        closing = true;
        return true;
    }
    if (authorized) {
        if (c != Command::Cancel)
            return false;
        authorized = false;
        ++current.attempt;
        current.sequence = 0;
        current.phase = Phase::Checking;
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
    const auto &h = current.home;
    switch (c) {
    case Command::CancelSettings:
        editing = false;
        break;
    case Command::Start:
        if (current.phase != Phase::Idle)
            return false;
        break;
    case Command::Retry:
        if (!current.retry())
            return false;
        break;
    case Command::Refresh:
        break;
    case Command::RetryNotes:
    case Command::Select:
        if (!h || !h->inventory)
            return false;
        break;
    case Command::Play:
    case Command::PlayOffline:
    case Command::RetryAttempt:
    case Command::Continue:
        if (!h || !h->playable())
            return false;
        if (c == Command::RetryAttempt) {
            if (!h->retryAttempt || !current.retry())
                return false;
        } else if (c == Command::Continue) {
            if (current.phase != Phase::ConfirmAssets)
                return false;
        } else if ((current.phase != Phase::Ready && current.phase != Phase::Cancelled) ||
                   h->offline != (c == Command::PlayOffline))
            return false;
        authorized = true;
        break;
    default:
        return false;
    }
    ++current.attempt;
    current.sequence = 0;
    current.phase = Phase::Checking;
    if (c == Command::Start || c == Command::CancelSettings || c == Command::Refresh ||
        c == Command::Retry)
        current.home.reset();
    return true;
}
bool Session::accept(Snapshot s) {
    if (closing || launched || editing || current.retry() || s.attempt != current.attempt ||
        s.sequence <= current.sequence)
        return false;
    if (!authorized &&
        (s.phase == Phase::Starting || s.phase == Phase::Done || s.phase == Phase::Installing ||
         s.phase == Phase::Download || s.phase == Phase::Streaming || s.phase == Phase::Verifying))
        return false;
    if (s.home && current.home &&
        (s.home->context < current.home->context || s.home->catalog < current.home->catalog ||
         s.home->selection < current.home->selection))
        return false;
    if (s.retry() || s.phase == Phase::Ready || s.phase == Phase::ConfirmAssets ||
        s.phase == Phase::Changed || s.phase == Phase::Cancelled)
        authorized = false;
    current = std::move(s);
    return true;
}
bool Session::consumeLaunch(uint64_t id) {
    if (!authorized || id != current.attempt || closing || launched || editing ||
        current.phase != Phase::Starting)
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
