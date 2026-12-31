#include "../support/session_fixture.hpp"
using namespace sa;
int main() {
    CHECK(version("v0.10.0") > version("v0.9.9"));
    CHECK(!version("v1.0.0-beta"));
    CHECK(!version("v1.2"));
    LocalGame g{"game", "linux-x86-64", "v1.0.0", "", "hash"};
    CHECK(decide(g, Release{"v1.0.0"}, false) == Phase::Starting);
    CHECK(decide(g, Release{"v0.9.0"}, false) == Phase::Starting);
    g.blocker = Phase::Conflict;
    CHECK(decide(g, Release{"v1.0.0"}, false) == Phase::Conflict);
    Fixture f;
    CHECK(f.session.command(Command::Start));
    CHECK(f.publish(Phase::Starting));
    CHECK(!f.session.accept(f.events.back()));
    CHECK(f.session.consumeLaunch(1));
    CHECK(!f.session.consumeLaunch(1));
}
