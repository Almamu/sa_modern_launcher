#include "../support/session_fixture.hpp"
#include "core/storage.hpp"
using namespace sa;
int main() {
    CHECK(selectSource("", {}).empty());
    CHECK(selectSource("", {"A", "A"}) == "A");
    CHECK(selectSource("", {"A", "B"}).empty());
    CHECK(selectSource("B", {"A", "B"}) == "B");
    CHECK(selectSource("missing", {"A"}).empty());
    Preferences saved;
    saved.source = "B";
    auto draft = saved;
    draft.portableGame = "../escape";
    CHECK(!validGameSubdir(draft.portableGame));
    CHECK(!validGameSubdir("Archives"));
    CHECK(validGameSubdir("My Game"));
    draft = {};
    CHECK(draft.source.empty() && saved.source == "B");
}
