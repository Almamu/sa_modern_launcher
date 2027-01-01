#include "../support/session_fixture.hpp"
using namespace sa;
int main() {
    auto inv = std::make_shared<HomeInventory>();
    inv->builds = {"windows-x64", "windows-x86"};
    inv->complete = true;
    auto add = [&](std::string tag, std::string build, bool remote = true) {
        Release r{tag, "archive", "sha256:abc", 1, 2, 100, 3, build};
        inv->candidates.push_back({r, false, !remote, remote});
    };
    add("v1.9.0", "windows-x64");
    add("v1.10.0", "windows-x86");
    add("v1.10.0", "windows-x86");
    add("v2.0.0", "linux-x86-64");
    Home h;
    h.inventory = inv;
    resolve(h);
    CHECK(h.rows.size() == 2 && h.target.release.tag == "v1.10.0");
    h.choice.tag = "v1.10.0";
    resolve(h);
    CHECK(h.choice.tag == h.target.release.tag);
    h.choice.tag = "v3.0.0";
    resolve(h);
    CHECK(!h.playable() && h.choice.tag == "v3.0.0");
    inv->installed = {Release{"v1.11.0", "archive", "sha256:def", 4, 5, 100, 6, "windows-x64"},
                      "proof", true};
    h.choice = {};
    resolve(h);
    CHECK(h.target.installed && h.published == "v1.10.0");
    h.choice.tag = "v1.9.0";
    resolve(h);
    CHECK(h.target.release.tag == h.choice.tag);
    add("v1.9.0", "windows-x64", false);
    inv->candidates.back().release.digest = "sha256:xyz";
    resolve(h);
    CHECK(!h.playable() && h.copies.size() == 2);
    h.choice.digest = "sha256:xyz";
    resolve(h);
    CHECK(h.playable() && h.target.saved);
    inv->complete = false;
    h.choice = {};
    resolve(h);
    CHECK(h.offline && h.target.installed);
    inv->installed.intact = false;
    resolve(h);
    CHECK(!h.playable());
    inv->installed = {};
    resolve(h);
    CHECK(h.target.saved && h.target.release.tag == "v1.9.0");
    inv->builds = {"windows-x86"};
    resolve(h);
    CHECK(!h.playable());
}
