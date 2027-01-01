#pragma once
#include "local_game.hpp"
#include "release.hpp"
namespace sa {
class Session {
    Snapshot current;
    bool authorized = false, closing = false, launched = false, editing = false;

  public:
    const Snapshot &state() const { return current; }
    bool preparing() const { return authorized; }
    bool command(Command);
    bool accept(Snapshot);
    bool consumeLaunch(uint64_t attempt);
};
Phase repairDecision(bool playable, bool damaged, bool available);
Phase installDecision(bool managed, const LocalGame &, const Release &);
Phase decide(const LocalGame &, const Release &, bool explicitPlay);
} // namespace sa
