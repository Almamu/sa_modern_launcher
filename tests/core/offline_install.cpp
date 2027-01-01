#include "../support/session_fixture.hpp"
#include "core/transfer.hpp"
using namespace sa;
int main() {
    std::vector<Release> library;
    CHECK(!offlineRelease(library, "linux-x86-64", ""));
    for (auto tag : {"v8.9.0", "v8.10.0", "v9.0.0-beta", "main"}) {
        Release r{tag};
        r.platform = "linux-x86-64";
        library.push_back(r);
    }
    Release foreign{"v10.0.0"};
    foreign.platform = "windows-x64";
    library.push_back(foreign);
    CHECK(offlineRelease(library, "linux-x86-64", "")->tag == "v8.10.0");
    CHECK(offlineRelease(library, "linux-x86-64", "v8.9.0")->tag == "v8.9.0");
    CHECK(!offlineRelease(library, "linux-x86-64", "v7.0.0"));
    CHECK(!offlineRelease(library, "macos-arm64", ""));
    CHECK(!offlineRelease(library, "linux-x86-64", "v8.8.0"));
}
