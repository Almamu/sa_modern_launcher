#include "../support/package_fixture.hpp"
#include "adapters/platform/storage.hpp"
using namespace sa;
#include "adapters/inspect.hpp"
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc == 3 && app.arguments()[1] == "--source") {
        try {
            auto base = inspectSource(QFileInfo(app.arguments()[2]).canonicalFilePath(), false);
            fprintf(stderr, "Observed %zu required assets\n", base.assets.size());
            return 0;
        } catch (Failure f) {
            fprintf(stderr, "Invalid: %s\n", f.detail.c_str());
            return 1;
        }
    }
    if (app.arguments().contains("--synthetic")) {
        QFile child(app.applicationFilePath());
        CHECK(child.open(QFile::ReadOnly));
        auto program = child.readAll();
        for (auto mode : {Distribution::Portable, Distribution::Installed}) {
            fixture::Installation f;
            auto paths = resolveStorage(mode, f.root, f.root + "/config", f.root + "/user",
                                        f.root + "/cache");
            auto root = paths.runtime;
            CHECK(QDir().mkpath(root));
            const QString tag = "v8.9.0";
            fixture::Package p(paths.archives, tag, platform(), fixture::Fault::None, program);
            auto original = hashFile(f.source + "/data/gta.dat");
            auto inventory = unpack(p.path, p.name, root, nullptr, root, p.digest);
            auto before = inspect(root, false, inventory, tag);
            CHECK(before.game.playable());
            Store store(root);
            store.prepare();
            store.recover();
            saveJson(store.base + "/receipt.json", {{"tag", "stale"}});
            CHECK(!inspect(root, false).game.playable());
            CHECK(QFile::remove(root + "/data/gta.dat"));
            auto missing = inspect(root, false, inventory, tag);
            CHECK(!missing.game.playable() && missing.missing.contains("data/gta.dat"));
            Snapshot s;
            Release r{tag.toStdString(), p.name.toStdString(), "sha256:" + p.digest.toStdString()};
            r.platform = platform().toStdString();
            auto fixed = activate(store, missing, r, p.path, p.digest, s, [](Snapshot) {}, false);
            CHECK(fixed.game.playable());
            CHECK(hashFile(f.source + "/data/gta.dat") == original);
            CHECK(hashFile(root + "/data/gta.dat") != original);
            CHECK(hashFile(p.path) == p.digest);
            fixture::write(p.path, "corrupt");
            try {
                unpack(p.path, p.name, {}, nullptr, {}, p.digest);
                CHECK(false);
            } catch (Failure e) {
                CHECK(e.phase == Phase::Integrity);
            }
        }
        return 0;
    }
    if (argc != 3)
        return 2;
    auto r = sa::inspect(QFileInfo(app.arguments()[1]).canonicalFilePath(), false);
    fprintf(stderr, "version=%s issue=%s owned=%lld protected=%lld\n", r.game.tag.c_str(),
            r.game.problem.c_str(), (long long)r.owned.size(), (long long)r.protectedPaths.size());
    return !r.game.playable() || r.game.tag != argv[2];
}
