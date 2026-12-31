#include "adapters/network.hpp"
#include "adapters/update.hpp"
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
        download(release, d.path() + "/player", s, [&](Snapshot) { ++updates; }, false);
        fprintf(stderr, "verified %s %llu bytes %d events\n", release.asset.c_str(),
                (unsigned long long)s.received, updates);
    } catch (Failure f) {
        fprintf(stderr, "error %d\n", int(f.phase));
        return 1;
    }
}
