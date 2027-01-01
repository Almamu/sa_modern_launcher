#include "../support/session_fixture.hpp"
#include "core/installation/file_plan.hpp"
using namespace sa;
int main() {
    Release remote{"v8.10.0", "asset", "", 1, 2, 100, 3};
    CHECK(installDecision(false, {}, remote) == Phase::Download);
    CHECK(installDecision(true, {}, remote) == Phase::Invalid);
    CHECK(installDecision(false, {}, Release{"v8.10.0"}) == Phase::Unsupported);
    LocalGame local{"game", "native", "v8.9.0", "", "hash"};
    CHECK(installDecision(true, local, remote) == Phase::Download);
    local.tag = "v9.0.0";
    CHECK(installDecision(true, local, remote) == Phase::Starting);
    local.tag.clear();
    CHECK(installDecision(true, local, remote) == Phase::Unknown);
    CHECK(fileAction("user", "old", "new") == Action::Block);
    CHECK(fileAction("old", "old", "new") == Action::Replace);
    CHECK(fileAction("new", "", "new") == Action::Skip);
    CHECK(fileAction("", "", "new") == Action::Create);
    Fixture f;
    CHECK(f.session.command(Command::Start));
    CHECK(!f.publish(Phase::Download));
    f.ready();
    CHECK(f.session.command(Command::Play));
    for (auto p : {Phase::Download, Phase::Streaming, Phase::Installing, Phase::Verifying}) {
        CHECK(f.publish(p));
        CHECK(!f.session.consumeLaunch(1));
    }
    CHECK(f.session.command(Command::Close));
    CHECK(!f.publish(Phase::Starting));
    Fixture failure;
    CHECK(failure.session.command(Command::Start));
    failure.ready();
    CHECK(failure.session.command(Command::Play));
    CHECK(failure.publish(Phase::Download));
    CHECK(failure.publish(Phase::Integrity));
    CHECK(!failure.session.command(Command::Play));
    CHECK(!failure.publish(Phase::Starting));
    CHECK(failure.session.command(Command::Retry));
}
