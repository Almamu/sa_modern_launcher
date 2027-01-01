#include "../support/session_fixture.hpp"
using namespace sa;
int main() {
    CHECK(repairDecision(true, false, false) == Phase::MissingArchive);
    CHECK(repairDecision(true, true, false) == Phase::DamagedArchive);
    CHECK(repairDecision(false, true, false) == Phase::UnsafeRepair);
    CHECK(repairDecision(false, false, true) == Phase::Installing);
    CHECK(!Snapshot{Phase::UnsafeRepair}.play());
    CHECK(!Snapshot{Phase::LocalCheck}.retry());
    LocalGame g{"game", "linux", "", "", "before"};
    CHECK(decide(g, {}, false) == Phase::Offline);
    CHECK(decide(g, Release{"v1.0.0"}, false) == Phase::Unknown);
    CHECK(decide(g, {}, true) == Phase::Starting);
    g.blocker = Phase::Invalid;
    CHECK(decide(g, {}, false) == Phase::Blocked);
    CHECK(decide(g, {}, true) != Phase::Starting);
    Fixture f;
    CHECK(f.session.command(Command::Start));
    CHECK(!f.session.command(Command::Play));
    CHECK(f.publish(Phase::Offline));
    auto previous = f.session.state();
    CHECK(f.session.command(Command::Retry));
    CHECK(!f.session.command(Command::Retry));
    CHECK(!f.session.accept(previous));
    CHECK(f.publish(Phase::Blocked));
    CHECK(!f.session.command(Command::Play));
    CHECK(f.session.command(Command::Retry));
    CHECK(f.publish(Phase::Unknown));
    CHECK(!f.session.command(Command::Play));
    CHECK(f.session.command(Command::Retry));
    f.ready(true);
    CHECK(!f.session.command(Command::Play));
    CHECK(f.session.command(Command::PlayOffline));
}
