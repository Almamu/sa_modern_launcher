#include "../support/installation_fixture.hpp"
#include "adapters/preferences.hpp"
#include "adapters/transfer.hpp"
using namespace sa;
int main() try {
    fixture::Installation f;
    auto p = resolveStorage(Distribution::Portable, f.root, {}, {}, {});
    auto installed = resolveStorage(Distribution::Installed, f.root, f.root + "/config",
                                    f.root + "/user", f.root + "/cache");
    Preferences prefs;
    prefs.source = f.source.toStdString();
    savePreferences(p, prefs);
    CHECK(loadPreferences(p).source == prefs.source);
    CHECK(!switched(p));
    std::atomic_bool stop = true;
    try {
        migrate(p, installed, prefs, {}, stop);
        CHECK(false);
    } catch (Failure) {
    }
    CHECK(!switched(p));
    stop = false;
    fixture::write(installed.runtime + "/foreign", "keep");
    try {
        migrate(p, installed, prefs, {}, stop);
        CHECK(false);
    } catch (Failure) {
    }
    CHECK(!switched(p));
    CHECK(QFile::remove(installed.runtime + "/foreign"));
    migrate(p, installed, prefs, {}, stop);
    CHECK(switched(p));
    migrate(p, installed, prefs, {}, false);
    CHECK(switched(p));
    try {
        requireSpace(transferSize(p, {}), 0);
        CHECK(false);
    } catch (Failure error) {
        CHECK(error.phase == Phase::Space);
    }
    CHECK(loadPreferences(installed).source == prefs.source);
    CHECK(loadPreferences(p).source == prefs.source);
    CHECK(!QFileInfo::exists(installed.runtime + "/models/gta3.img"));
    return 0;
} catch (Failure f) {
    fprintf(stderr, "migration failed %d %s\n", int(f.phase), f.detail.c_str());
    return 1;
}
