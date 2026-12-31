#include "adapters/network.hpp"
#include "adapters/platform/root.hpp"
#include "adapters/update.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 3)
        return 2;
    auto root = QFileInfo(app.arguments()[1]).canonicalFilePath();
    Store store(root);
    Lock lock(root);
    try {
        store.recover();
        auto before = inspect(root, false);
        auto name = app.arguments()[2];
        if (!before.game.playable() || before.game.tag != "v0.4.0")
            return 3;
        auto release = discover(readJson(name + "/meta.json"), platform());
        if (decide(before.game, release, false) != Phase::Download)
            return 4;
        store.prepare();
        QFile sums(name + "/SHA256SUMS");
        if (!sums.open(QFile::ReadOnly))
            return 5;
        auto archive = name + "/" + q(release.asset);
        if (hashFile(archive) != expectedDigest(sums.readAll(), q(release.asset)))
            return 6;
        if (!QFile::copy(archive, store.base + "/download"))
            return 7;
        Snapshot s;
        auto updated = apply(store, before, release, s, [](Snapshot) {}, false);
        auto again = inspect(root, false);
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
