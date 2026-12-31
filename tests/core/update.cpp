#include "../support/session_fixture.hpp"
#include "core/installation/file_plan.hpp"
using namespace sa;
int main() {
    CHECK(fileAction("user", "old", "new") == Action::Block);
    CHECK(fileAction("old", "old", "new") == Action::Replace);
    CHECK(fileAction("new", "", "new") == Action::Skip);
    CHECK(fileAction("", "", "new") == Action::Create);
    Fixture f;
    CHECK(f.session.command(Command::Start));
    for (auto p : {Phase::Download, Phase::Streaming, Phase::Installing, Phase::Verifying}) {
        CHECK(f.publish(p));
        CHECK(!f.session.consumeLaunch(1));
    }
    CHECK(f.session.command(Command::Close));
    CHECK(!f.publish(Phase::Starting));
    Fixture failure;
    CHECK(failure.session.command(Command::Start));
    CHECK(failure.publish(Phase::Download));
    CHECK(failure.publish(Phase::Integrity));
    CHECK(!failure.session.command(Command::Play));
    CHECK(!failure.publish(Phase::Starting));
    CHECK(failure.session.command(Command::Retry));
}
