#include "../support/package_fixture.hpp"
#include "../support/session_fixture.hpp"
#include "adapters/inspect.hpp"
#include "adapters/library.hpp"
#include "adapters/network.hpp"
#include "adapters/preferences.hpp"
#include "runtime/workflow.hpp"
#include <QtNetwork>
using namespace sa;
// Live mode reads player data in place and confines all mutations to a temporary root.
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
    if (argc != 3 || !version(app.arguments()[2].toStdString()))
        return 2;
    const auto source = QFileInfo(app.arguments()[1]).canonicalFilePath();
    const auto tag = app.arguments()[2];
    QTemporaryDir temporary;
    CHECK(temporary.isValid());
    const auto root = QFileInfo(temporary.path()).canonicalFilePath();
    const auto paths = resolveStorage(Distribution::Portable, root, {}, {}, {});
    QHash<QString, QByteArray> records;
    EvidenceStore trust{[&](QString k) { return records.value(k); },
                        [&](QString k, QByteArray v) {
                            records.insert(k, v);
                            return true;
                        }};
    Library library(paths.archives, trust);
    const auto url = QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases/");
    auto metadata = [&](QString endpoint) {
        return QJsonDocument::fromJson(request(url + endpoint, false, QDeadlineTimer(29000)))
            .object();
    };
    const auto previous = metadata("tags/" + tag);
    auto seed = discover(previous, platform());
    // Older releases may predate the universal macOS bundle.
    for (const auto &host : compatibleBuilds()) {
        if (seed.assetId)
            break;
        seed = discover(previous, host);
    }
    CHECK(q(seed.tag) == tag && seed.assetId && seed.checksumsId);
    auto latest = discover(metadata("latest"), platform());
    CHECK(latest.numeric() > seed.numeric());
    auto archive = root + "/download";
    Snapshot state;
    auto sums = download(seed, archive, state, [](Snapshot) {}, false);
    auto p = library.retain(seed, archive, sums, expectedDigest(sums, q(seed.asset)));
    CHECK(QDir().mkpath(paths.runtime));
    Store store(paths.runtime);
    CHECK(
        activate(store, {}, seed, p.path, p.digest, state, [](Snapshot) {}, false).game.playable());
    auto run = workflow(source, paths, trust);
    int handoffs = 0;
    bool transfer = false;
    auto capture = [&](Snapshot next) {
        transfer |= next.phase == Phase::Download || next.phase == Phase::Streaming;
        state = next;
    };
    // Exercise launch authorization without starting an interactive game.
    auto refuse = [&] {
        ++handoffs;
        return false;
    };
    auto prepare = [&](int id) {
        run({Command::Refresh, quint64(id)}, capture, false);
        CHECK(state.phase == Phase::Ready && state.home->playable() && !transfer);
        run({state.home->offline ? Command::PlayOffline : Command::Play,
             quint64(id + 1),
             refuse,
             {},
             state.home},
            capture, false);
        if (state.phase == Phase::ConfirmAssets)
            run({Command::Continue, quint64(id + 2), refuse, {}, state.home}, capture, false);
        CHECK(state.phase == Phase::Interrupted);
    };
    prepare(1);
    CHECK(transfer && handoffs == 1);
    auto current = library.find(latest);
    CHECK(!current.path.isEmpty() && library.verified().size() == 2);
    transfer = false;
    prepare(4);
    CHECK(!transfer && handoffs == 2);
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    const auto exe = paths.runtime + "/" + executable();
    CHECK(QFile::remove(exe));
    prepare(7);
    CHECK(state.home->offline && QFileInfo::exists(exe) && handoffs == 3);
    CHECK(QFile::remove(exe));
    CHECK(QFile::resize(current.path, 8));
    run({Command::Refresh, 10}, capture, false);
    CHECK(!state.home->playable() && handoffs == 3 && !transfer);
    CHECK(hashFile(p.path) == p.digest);
    fprintf(
        stderr,
        "Verified %s -> %s, repeat without transfer, local repair and blocked corrupt repair.\n",
        seed.tag.c_str(), latest.tag.c_str());
    return 0;
}
