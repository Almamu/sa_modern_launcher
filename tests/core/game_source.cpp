#include "core/validation/integrity.hpp"
#include "../support/session_fixture.hpp"
#include "core/validation/installation.hpp"
#include "core/installation/file_plan.hpp"
using namespace sa;
int main() {
    Inventory records{{"game", Entry{std::string(64, 'a'), 100, true}}};
    auto modified = records;
    CHECK(sameInventory(records, modified));
    modified["game"].mode = 0755;
    CHECK(!sameInventory(records, modified));
    modified = records;
    modified["extra"] = Entry{};
    CHECK(!sameInventory(records, modified));
    BaseSource source{"A", "first", "pc", {{"data/gta.dat", "", AssetStatus::Modified}}};
    CHECK(eligible(source));
    CHECK(sameSource(source, source));
    auto other = source;
    other.identity = "second";
    other.path = "B";
    CHECK(!sameSource(source, other));
    other = source;
    other.identity.clear();
    CHECK(!sameSource(source, other));
    other = source;
    other.assets.front().status = AssetStatus::Missing;
    CHECK(!sameSource(source, other));
    CHECK(fileAction("", "", "release") == Action::Create);
}
