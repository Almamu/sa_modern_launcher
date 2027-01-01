#include "../support/installation_fixture.hpp"
#include "adapters/preferences.hpp"
#include "adapters/transfer.hpp"
#include "adapters/platform/root.hpp"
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
    auto file = p.preferences + "/preferences.json";
    CHECK(!readJson(file).contains("gameVersion"));
    CHECK(loadPreferences(p).gameVersion.empty() && !loadPreferences(p).versionReset);
    auto original = readJson(file);
    original["other"] = 42;
    for (QJsonValue bad : {QJsonValue(7), QJsonValue(""), QJsonValue("v01.2.3"),
                           QJsonValue("v1.2.3-rc1"), QJsonValue("v99999999999.0.0")}) {
        auto invalid = original;
        invalid["gameVersion"] = bad;
        saveJson(file, invalid);
        {
            Lock busy(p.preferences);
            auto reset = loadPreferences(p);
            CHECK(reset.versionReset && reset.versionSaveFailed && reset.gameVersion.empty());
            CHECK(readJson(file) == invalid);
        }
        const auto reset = loadPreferences(p);
        CHECK(reset.versionReset && !reset.versionSaveFailed);
        CHECK(readJson(file) == original);
    }
    CHECK(QDir().rename(f.source, f.source + "-offline"));
    saveChoice(p, "v99.0.0");
    CHECK(loadPreferences(p).gameVersion == "v99.0.0");
    CHECK(readJson(file)["other"] == 42);
    {
        Lock busy(p.preferences);
        try {
            saveChoice(p, "v1.0.0");
            CHECK(false);
        } catch (Failure e) {
            CHECK(e.phase == Phase::Busy);
        }
    }
    CHECK(loadPreferences(p).gameVersion == "v99.0.0");
    saveChoice(p, "");
    CHECK(readJson(file) == original);
    CHECK(QDir().rename(f.source + "-offline", f.source));
    prefs.gameVersion = "v99.0.0";
    savePreferences(p, prefs);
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
    CHECK(loadPreferences(installed).gameVersion == prefs.gameVersion);
    CHECK(loadPreferences(p).source == prefs.source);
    CHECK(!QFileInfo::exists(installed.runtime + "/models/gta3.img"));
    return 0;
} catch (Failure f) {
    fprintf(stderr, "migration failed %d %s\n", int(f.phase), f.detail.c_str());
    return 1;
}
