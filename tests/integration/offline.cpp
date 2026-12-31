#include "../support/session_fixture.hpp"
#include "adapters/inspect.hpp"
#include "adapters/network.hpp"
#include "runtime/workflow.hpp"
#include <QtNetwork>
using namespace sa;
// Run explicitly on a disposable installation with a known executable.
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc != 2)
        return 2;
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    auto root = QFileInfo(app.arguments()[1]).canonicalFilePath();
    auto run = workflow(root);
    Snapshot state;
    auto capture = [&](Snapshot s) { state = s; };
    QElapsedTimer clock;
    clock.start();
    run(false, capture, false);
    fprintf(stderr, "offline warning at %lld ms, state %d\n", (long long)clock.elapsed(),
            int(state.phase));
    CHECK(clock.elapsed() <= 30000);
    CHECK(state.phase == Phase::Offline);
    auto path = root + "/" + executable();
    CHECK(QFile::rename(path, path + ".saved"));
    run(true, capture, false);
    auto blocked = state.phase;
    run(false, capture, false);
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
