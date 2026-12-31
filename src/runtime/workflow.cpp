#include "workflow.hpp"
#include "adapters/network.hpp"
#include "adapters/platform/root.hpp"
#include "adapters/update.hpp"
namespace sa {
Work workflow(QString root) {
    return [root, prior = std::string{}](bool play, Publish publish,
                                         const std::atomic_bool &stop) mutable {
        Snapshot s;
        s.folder = root.toStdString();
        auto report = [&](Phase p) {
            s.phase = p;
            publish(s);
        };
        try {
            if (root.isEmpty())
                throw Failure{Phase::Invalid};
            Lock lock(root);
            Store store(root);
            auto restore = [&] {
                if (!store.pending())
                    return;
                report(Phase::Restoring);
                try {
                    store.recover();
                } catch (Failure f) {
                    throw Failure{f.phase == Phase::Locked ? Phase::Locked : Phase::RecoveryFailed};
                }
            };
            restore();
            if (stop)
                return;
            report(Phase::Checking);
            QDeadlineTimer deadline(29500);
            auto local = inspect(root, stop);
            auto &game = local.game;
            s.local = game.tag;
            s.detail = game.problem;
            Release release;
            if (!play) {
                try {
                    auto data =
                        request("https://api.github.com/repos/Almamu/sa_modern/releases/latest",
                                stop, deadline);
                    auto m = QJsonDocument::fromJson(data).object();
                    release = discover(m, q(game.platform));
#ifdef Q_OS_MACOS
                    if (QSysInfo::currentCpuArchitecture() == "arm64") {
                        auto universal = discover(m, "macos-universal");
                        release = universal.assetId ? universal : discover(m, "macos-arm64");
                    }
#endif
                } catch (const Failure &) {
                }
            }
            if (stop)
                return;
            // A receipt can help identify a new release, but never authorizes replacement.
            if (!play && game.playable() && game.tag.empty() && !release.digest.empty()) {
                auto receipt = readJson(store.base + "/receipt.json");
                auto files = receipt["files"].toObject();
                if (receipt["schema"] == 1 && receipt["platform"] == q(game.platform) &&
                    receipt["tag"] == q(release.tag) &&
                    "sha256:" + receipt["archive"].toString() == q(release.digest) &&
                    files.value(executable()).toObject()["digest"] == q(game.fingerprint) &&
                    files.contains("data/script/main.scm") &&
                    files.contains("data/script/script.img")) {
                    auto confirmed = inspect(root, stop, files, q(release.tag));
                    if (confirmed.game.playable())
                        local = std::move(confirmed);
                }
            }
            if (play && prior != game.fingerprint)
                throw Failure{Phase::Conflict, game.executable};
            prior = game.fingerprint;
            auto action = decide(game, release, play);
            if (action == Phase::Download) {
                s.target = release.tag;
                try {
                    store.prepare();
                    download(release, store.base + "/download", s, publish, stop);
                    local = apply(store, local, release, s, publish, stop);
                } catch (const Failure &) {
                    restore();
                    throw;
                }
            } else if (action != Phase::Starting) {
                report(action);
                return;
            }
            if (stop)
                return;
            report(Phase::Starting);
            if (digestAt(root, executable()) != q(game.fingerprint))
                throw Failure{Phase::Conflict, game.executable};
            if (stop)
                return;
            if (!launch(root, executable()))
                throw Failure{Phase::LaunchFailed};
            report(Phase::Done);
        } catch (Failure f) {
            s.detail = f.detail;
            report(f.phase);
        }
    };
}
} // namespace sa
