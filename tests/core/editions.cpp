#include "../support/session_fixture.hpp"
#include "core/catalog/compatibility.hpp"
int main() {
    CHECK(sa::discGroup("data/maps/la/foo.ipl") == "map");
    CHECK(sa::discGroup("data/maps/occlula.ipl").empty());
    CHECK(sa::discGroup("data/plants.dat") == "independent");
    CHECK(sa::discGroup("audio/sfx").empty());
    CHECK(!sa::compatible("map", true, false));
    CHECK(sa::compatible("independent", false, true));
}
