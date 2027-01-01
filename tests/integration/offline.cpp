#include "../support/package_fixture.hpp"
#include "../support/session_fixture.hpp"
#include "adapters/inspect.hpp"
#include "adapters/network.hpp"
#include "runtime/workflow.hpp"
#include <QtNetwork>
using namespace sa;
// Run explicitly on a disposable installation with a known executable.
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (app.arguments().contains("--synthetic")) {
        fixture::Installation f;
        CHECK(QDir().mkpath(f.runtime));
        QFile program(app.applicationFilePath());
        CHECK(program.open(QFile::ReadOnly));
        fixture::Package p(f.library, "v8.10.0", platform(), fixture::Fault::None,
                           program.readAll());
        auto inventory = unpack(p.path, p.name, f.runtime, nullptr, f.runtime, p.digest);
        auto installed = inspect(f.runtime, false, inventory, "v8.10.0");
        CHECK(installed.game.playable());
        CHECK(QFile::remove(f.runtime + "/" + executable()));
        auto missing = inspect(f.runtime, false, inventory, "v8.10.0");
        CHECK(!missing.game.playable());
        Store store(f.runtime);
        Snapshot s;
        Release r{"v8.10.0", p.name.toStdString(), "sha256:" + p.digest.toStdString()};
        r.platform = platform().toStdString();
        CHECK(activate(
                  store, missing, r, p.path, p.digest, s, [](Snapshot) {}, false)
                  .game.playable());
        for (bool damaged : {false, true}) {
            CHECK(repairDecision(true, damaged, false) ==
                  (damaged ? Phase::DamagedArchive : Phase::MissingArchive));
            CHECK(repairDecision(false, damaged, false) == Phase::UnsafeRepair);
        }
        fixture::write(f.runtime + "/" + executable(), "modified");
        CHECK(!inspect(f.runtime, false, inventory, "v8.10.0").game.playable());
        CHECK(!inspect(f.runtime, false).game.playable());
        return 0;
    }
    if (argc != 2)
        return 2;
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    auto root = QFileInfo(app.arguments()[1]).canonicalFilePath();
    auto run = workflow(root);
    Snapshot state;
    auto capture = [&](Snapshot s) { state = s; };
    QElapsedTimer clock;
    clock.start();
    run({Command::Start, 1}, capture, false);
    fprintf(stderr, "offline warning at %lld ms, state %d\n", (long long)clock.elapsed(),
            int(state.phase));
    CHECK(clock.elapsed() <= 30000);
    CHECK(state.phase == Phase::Offline);
    auto path = root + "/" + executable();
    CHECK(QFile::rename(path, path + ".saved"));
    run({Command::Play, 2}, capture, false);
    auto blocked = state.phase;
    run({Command::Start, 1}, capture, false);
    auto both = state.phase;
    CHECK(QFile::rename(path + ".saved", path));
    CHECK(blocked == Phase::Conflict || blocked == Phase::Invalid);
    CHECK(both == Phase::Blocked);
    QNetworkProxy::setApplicationProxy(QNetworkProxy::NoProxy);
    CHECK(discover(QJsonDocument::fromJson(
                       request("https://api.github.com/repos/Almamu/sa_modern/releases/latest",
                               false, QDeadlineTimer(30000)))
                       .object(),
                   platform())
              .assetId);
}
