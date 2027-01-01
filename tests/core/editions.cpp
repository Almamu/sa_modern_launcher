#include "../support/session_fixture.hpp"
#include "core/catalog/compatibility.hpp"
int main() {
    sa::MapEvidence map;
    CHECK(map.observe(sa::AssetStatus::Modified));
    CHECK(map.observe(sa::AssetStatus::Disc));
    CHECK(!map.observe(sa::AssetStatus::Clean));
    CHECK(!sa::MapEvidence{}.observe(sa::AssetStatus::Missing));
    CHECK(sa::assetStatus(true, 12, false, false) == sa::AssetStatus::Modified);
    CHECK(sa::assetStatus(false, 12, false, false) == sa::AssetStatus::Missing);
    CHECK(sa::assetStatus(true, 0, true, false) == sa::AssetStatus::Missing);
    CHECK(sa::discGroup("data/maps/la/foo.ipl") == "map");
    CHECK(sa::discGroup("data/maps/occlula.ipl").empty());
    CHECK(sa::discGroup("data/plants.dat") == "independent");
    CHECK(sa::discGroup("audio/sfx").empty());
    CHECK(!sa::compatible("map", true, false));
    CHECK(sa::compatible("independent", false, true));
}
