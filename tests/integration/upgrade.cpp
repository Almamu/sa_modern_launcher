#include "../support/package_fixture.hpp"
#include "adapters/network.hpp"
#include "adapters/platform/root.hpp"
#include "adapters/update.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().contains("--synthetic")) {
        QFile child(app.applicationFilePath());
        CHECK(child.open(QFile::ReadOnly));
        auto program = child.readAll();
        for (auto state : {fixture::State::Base, fixture::State::Manual}) {
            fixture::Installation f(state);
            CHECK(QDir().mkpath(f.runtime));
            Store store(f.runtime);
            Inspection local;
            Snapshot s;
            auto hash = hashFile(f.source + "/data/gta.dat");
            for (auto tag : {"v8.9.0", "v8.10.0"}) {
                fixture::Package p(f.library, tag, platform(), fixture::Fault::None, program, tag);
                Release r{tag, p.name.toStdString(), "sha256:" + p.digest.toStdString()};
                r.platform = platform().toStdString();
                if (local.game.tag.empty()) {
                    // A player's existing file cannot become launcher-owned through a collision.
                    auto collision = f.runtime + "/data/gta.dat";
                    fixture::write(collision, "foreign");
                    try {
                        activate(store, local, r, p.path, p.digest, s, [](Snapshot) {}, false);
                        CHECK(false);
                    } catch (Failure e) {
                        CHECK(e.phase == Phase::Protected);
                    }
                    store.recover();
                    CHECK(hashFile(collision) ==
                          QCryptographicHash::hash("foreign", QCryptographicHash::Sha256).toHex());
                    CHECK(QFile::remove(collision));
                } else {
                    // Cancel after files and receipt have moved, before commit.
                    const auto prior = hashFile(store.base + "/receipt.json");
                    std::atomic_bool stop = false;
                    try {
                        activate(store, local, r, p.path, p.digest, s, [&](Snapshot state) {
                            if (state.phase == Phase::Verifying)
                                stop = true;
                        }, stop);
                        CHECK(false);
                    } catch (Failure e) {
                        CHECK(e.phase == Phase::Interrupted);
                    }
                    store.recover();
                    CHECK(hashFile(store.base + "/receipt.json") == prior);
                    CHECK(inspect(f.runtime, false, local.inventory, q(local.game.tag)).game.playable());
                }
                local = activate(store, local, r, p.path, p.digest, s, [](Snapshot) {}, false);
                CHECK(local.game.playable() && local.game.tag == tag && !store.pending());
                CHECK(hashFile(f.source + "/data/gta.dat") == hash);
                CHECK(hashFile(p.path) == p.digest);
                CHECK(inspect(f.runtime, false, local.inventory, tag).game.playable());
            }
        }
        return 0;
    }
    if (argc != 3)
        return 2;
    auto root = QFileInfo(app.arguments()[1]).canonicalFilePath();
    Store store(root);
    Lock lock(root);
    try {
        store.recover();
        auto before = inspect(root, false);
        auto name = app.arguments()[2];
        if (!before.game.playable())
            return 3;
        auto release = discover(readJson(name + "/meta.json"), platform());
        if (decide(before.game, release, false) != Phase::Download)
            return 4;
        store.prepare();
        QFile sums(name + "/SHA256SUMS");
        if (!sums.open(QFile::ReadOnly))
            return 5;
        auto archive = name + "/" + q(release.asset);
        const auto digest = expectedDigest(sums.readAll(), q(release.asset));
        if (hashFile(archive) != digest ||
            (!release.digest.empty() && q(release.digest) != "sha256:" + digest))
            return 6;
        release.digest = "sha256:" + digest.toStdString();
        if (!QFile::copy(archive, store.base + "/download"))
            return 7;
        Snapshot s;
        auto updated = apply(store, before, release, s, [](Snapshot) {}, false);
        auto again = inspect(root, false, updated.inventory, q(release.tag));
        if (decide(updated.game, release, false) != Phase::Starting ||
            decide(again.game, release, false) != Phase::Starting)
            return 8;
        fprintf(stderr, "Verified %s -> %s and repeat run\n", before.game.tag.c_str(),
                again.game.tag.c_str());
    } catch (Failure f) {
        fprintf(stderr, "Failure %d %s\n", int(f.phase), f.detail.c_str());
        store.recover();
        return 1;
    }
}
