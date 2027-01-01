#include "../support/host_fixture.hpp"
#include "../support/package_fixture.hpp"
using namespace fixture;
int main() {
    for (auto state :
         {State::Base, State::Manual, State::Managed, State::Damaged, State::Interrupted}) {
        Installation f(state);
        CHECK(QFileInfo::exists(f.source + "/" + sa::executable()) == (state == State::Manual));
        CHECK(sa::Store(f.runtime).pending() == (state == State::Interrupted));
        CHECK(QFileInfo::exists(f.runtime + "/" + sa::executable()) ==
              (state == State::Managed || state == State::Interrupted));
    }
    Installation f;
    for (auto tag : {"v8.9.0", "v8.10.0"})
        for (auto host : {"windows-x64", "linux-x86-64", "macos-universal"}) {
            Package p(f.library + "/" + tag + "/" + host, tag, host);
            CHECK(sa::expectedDigest(p.sums, p.name) == p.digest);
            CHECK(sa::unpack(p.path, p.name).contains("data/gta.dat"));
        }
    for (auto fault : {Fault::Traversal, Fault::Duplicate, Fault::WrongSum, Fault::Truncated}) {
        Package p(f.library, "v8.9.0", "windows-x64", fault);
        if (fault == Fault::WrongSum || fault == Fault::Truncated) {
            CHECK(sa::expectedDigest(p.sums, p.name) != sa::hashFile(p.path));
            continue;
        }
        try {
            sa::unpack(p.path, p.name);
            CHECK(false);
        } catch (sa::Failure e) {
            CHECK(e.phase == sa::Phase::Unsafe);
        }
    }
    Host host;
    CHECK(host.save("id", "proof"));
    const auto path = host.path("data");
    host.account = "bob";
    CHECK(host.read("id").isEmpty() && host.path("data") != path);
    host.account = "alice";
    host.locked = true;
    CHECK(host.read("id").isEmpty() && !host.save("id", "change"));
    host.advance(std::chrono::seconds(45));
    CHECK(host.now.count() == 45000);
    host.failAt = 2;
    host.beforePublish();
    try {
        host.beforePublish();
        CHECK(false);
    } catch (sa::Failure e) {
        CHECK(e.phase == sa::Phase::InstallFailed);
    }
    return 0;
}
