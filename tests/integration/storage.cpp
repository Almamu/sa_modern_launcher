#include "../support/host_fixture.hpp"
#include "adapters/platform/storage.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    CHECK(distribution() == Distribution::EXPECTED_DISTRIBUTION);
    CHECK(nativeStorage().managedUpdates == (distribution() == Distribution::PackageManaged));
    fixture::Host host;
    auto resolve = [&](Distribution distribution, QString home) {
        return resolveStorage(distribution, home, host.path("config"), host.path("data"),
                              host.path("cache"));
    };
    auto base = host.home.path();
    auto portable = resolve(Distribution::Portable, base + "/Game.app/Contents/MacOS");
    CHECK(portable.runtime == base + "/Game/Runtime");
    CHECK(portable.archives == base + "/Archives");
    auto moved = resolve(Distribution::Portable, base + "/moved");
    CHECK(moved.runtime == base + "/moved/Game/Runtime");
    auto original = QDir::currentPath();
    CHECK(QDir::setCurrent(base));
    auto installed = resolve(Distribution::Installed, "/read-only");
    CHECK(installed.runtime == host.path("data/Game/Runtime"));
    CHECK(installed.preferences == host.path("config"));
    CHECK(installed.archives == host.path("data/Archives"));
    CHECK(installed.cache == host.path("cache"));
    CHECK(QDir::setCurrent(original));
    auto package = resolve(Distribution::PackageManaged, "/read-only");
    CHECK(package.runtime == installed.runtime && package.managedUpdates &&
          !installed.managedUpdates);
    host.account = "bob";
    CHECK(resolve(Distribution::Installed, "/read-only").runtime != installed.runtime);
    CHECK(!QFileInfo::exists(installed.runtime));
}
