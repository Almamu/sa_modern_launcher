#include "adapters/network.hpp"
#include "adapters/library.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    try {
        auto data = request("https://api.github.com/repos/Almamu/sa_modern/releases/latest", false,
                            QDeadlineTimer(29000));
        auto release = discover(QJsonDocument::fromJson(data).object(), platform());
        if (!release.assetId)
            return 2;
        QTemporaryDir d;
        Snapshot s;
        int updates = 0;
        auto root = QFileInfo(d.path()).canonicalFilePath();
        auto path = root + "/player";
        auto sums = download(release, path, s, [&](Snapshot) { ++updates; }, false);
        auto digest = expectedDigest(sums, q(release.asset));
        QHash<QString, QByteArray> records;
        Library library(root + "/Archives", {[&](QString k) { return records.value(k); },
                                             [&](QString k, QByteArray v) {
                                                 records.insert(k, v);
                                                 return true;
                                             }});
        auto package = library.retain(release, path, sums, digest);
        auto runtime = root + "/Runtime";
        if (!QDir().mkdir(runtime))
            return 3;
        Store store(runtime);
        auto installed =
            activate(store, {}, release, package.path, digest, s, [](Snapshot) {}, false);
        if (!installed.game.playable() || store.pending() ||
            library.find(release).path != package.path ||
            !inspect(runtime, false, package.inventory, q(release.tag)).game.playable())
            return 4;
        fprintf(stderr, "Verified fresh runtime and repeat inspection of %lld entries.\n",
                static_cast<long long>(package.inventory.size()));
        fprintf(stderr, "verified %s %llu bytes %d events\n", release.asset.c_str(),
                (unsigned long long)s.received, updates);
    } catch (Failure f) {
        fprintf(stderr, "error %d %s\n", int(f.phase), f.detail.c_str());
        return 1;
    }
    return 0;
}
