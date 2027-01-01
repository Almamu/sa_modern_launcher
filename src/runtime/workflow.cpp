#include "adapters/preferences.hpp"
#include "core/transfer.hpp"
#include "workflow.hpp"
#include "adapters/library.hpp"
#include "adapters/network.hpp"
#include "adapters/platform/root.hpp"
#include "core/installation/file_plan.hpp"
#include <future>
namespace sa {
static constexpr auto releases = "https://api.github.com/repos/Almamu/sa_modern/releases/";
static QJsonObject metadata(QString path, const std::atomic_bool &stop) {
    return QJsonDocument::fromJson(request(QString(releases) + path, stop, QDeadlineTimer(29000)))
        .object();
}
static Release official(QString tag, QString host, const std::atomic_bool &stop) {
    if (!version(tag.toStdString()))
        throw Failure{Phase::Integrity};
    auto r = discover(metadata("tags/" + tag, stop), host);
    if (q(r.tag) != tag || !r.assetId || !r.checksumsId)
        throw Failure{Phase::Integrity};
    return r;
}
static SavedPackage acquire(Library &library, Store &store, const Release &r, Snapshot &s,
                            Publish publish, const std::atomic_bool &stop) {
    auto saved = library.find(r);
    if (!saved.path.isEmpty())
        return saved;
    store.prepare();
    auto file = store.base + "/download";
    auto sums = download(r, file, s, publish, stop);
    auto hash = expectedDigest(sums, q(r.asset));
    return library.retain(r, file, sums, hash);
}
static void ensureRuntime(QString root) {
    if (!QDir::isAbsolutePath(root) || QDir::cleanPath(root) != root)
        throw Failure{Phase::Unsafe};
    QStringList missing;
    QString current = root;
    while (!QFileInfo::exists(current)) {
        if (QFileInfo(current).isSymLink() || QFileInfo(current).absolutePath() == current)
            throw Failure{Phase::Unsafe};
        missing.prepend(current);
        current = QFileInfo(current).absolutePath();
    }
    if (directoryIdentity(current).isEmpty())
        throw Failure{Phase::Unsafe};
    for (auto path : missing)
        if (!QDir().mkdir(path) || directoryIdentity(path).isEmpty())
            throw Failure{Phase::Permission, path.toStdString()};
}
Work workflow(QString source, StoragePaths paths, EvidenceStore evidence, Preferences prefs) {
    return [=, library = Library(paths.archives, evidence), prior = std::string{},
            retrieve = false](Request input, Publish publish,
                              const std::atomic_bool &stop) mutable {
        const bool play = input.command == Command::Play;
        const auto root = paths.runtime;
        Snapshot s;
        s.folder = s.source = source.toStdString();
        s.installed = paths.mode == StorageMode::Installed;
        s.runtime = root.toStdString();
        s.archives = paths.archives.toStdString();
        auto report = [&](Phase p) {
            s.phase = p;
            publish(s);
        };
        try {
            report(Phase::Checking);
            const bool retrieving = retrieve && input.command == Command::Retry;
            retrieve = false;
            auto lookup = std::async(std::launch::async, [&]() {
                QJsonObject result;
                QElapsedTimer timer;
                timer.start();
                if (!play)
                    try {
                        result = metadata("latest", stop);
                    } catch (const Failure &) {
                    }
                if (timer.elapsed() >= 29500)
                    result = {};
                if (input.lookupFinished)
                    input.lookupFinished(play || !result.isEmpty());
                return result;
            });
            auto base = inspectSource(source, stop);
            if (stop)
                return;
            if (root == source || source.startsWith(root + "/") || paths.archives == source ||
                source.startsWith(paths.archives + "/"))
                throw Failure{Phase::Unsafe};
            ensureRuntime(root);
            Lock lock(root);
            Store store(root);
            if (store.pending()) {
                report(Phase::Restoring);
                store.recover();
            }
            const auto receiptPath = store.base + "/receipt.json";
            const bool managed = QFileInfo::exists(receiptPath);
            auto receipt = readJson(receiptPath);
            auto tag = receipt["tag"].toString();
            auto host = managed               ? receipt["platform"].toString()
                        : prefs.build.empty() ? platform()
                                              : q(prefs.build);
            if (!compatibleBuilds().contains(host))
                throw Failure{Phase::Unsupported};
            auto hash = receipt["archive"].toString();
            auto files = receipt["files"].toObject();
            s.build = host.toStdString();
            auto name = assetName(tag, host);
            auto meta = lookup.get();
            if (stop)
                return;
            auto remote = discover(meta, host);
            Inspection local;
            s.lookupFailed = remote.tag.empty();
            if (managed) {
                if (!version(tag.toStdString()) || !safeName(name) ||
                    !QRegularExpression("^[0-9a-f]{64}$").match(hash).hasMatch())
                    throw Failure{Phase::Integrity};
                s.local = tag.toStdString();
                bool trusted = library.trusts(name, hash, files);
                auto folder = paths.archives + "/" + hash + "-" + name;
                bool present = QFileInfo::exists(folder + "/" + name);
                SavedPackage saved;
                if (present) {
                    try {
                        saved = readPackage(folder);
                        if (saved.digest != hash || saved.release.asset != name.toStdString())
                            throw Failure{Phase::Integrity};
                        if (!trusted) {
                            auto derived = unpack(saved.path, name, {}, &stop, {}, hash);
                            if (library.trusts(name, hash, derived)) {
                                files = derived;
                                trusted = true;
                            }
                        }
                        if (!trusted && !s.lookupFailed) {
                            auto exact = remote.tag == s.local ? remote : official(tag, host, stop);
                            auto sums = request(QString(releases) + "assets/" +
                                                    QString::number(exact.checksumsId),
                                                stop, QDeadlineTimer(29000));
                            saved =
                                library.retain(exact, saved.path, sums, expectedDigest(sums, name));
                            files = saved.inventory;
                            trusted = true;
                        }
                    } catch (const Failure &) {
                        saved = {};
                    }
                }
                if (retrieving && (saved.path.isEmpty() || !trusted)) {
                    retrieve = true;
                    auto exact = official(tag, host, stop);
                    if (q(exact.asset) != name ||
                        (!exact.digest.empty() && q(exact.digest) != "sha256:" + hash))
                        throw Failure{Phase::Integrity};
                    auto sums =
                        request(QString(releases) + "assets/" + QString::number(exact.checksumsId),
                                stop, QDeadlineTimer(29000));
                    if (expectedDigest(sums, name) != hash)
                        throw Failure{Phase::Integrity};
                    exact.digest = "sha256:" + hash.toStdString();
                    saved = acquire(library, store, exact, s, publish, stop);
                    if (store.pending())
                        store.recover();
                    files = saved.inventory;
                    trusted = true;
                    retrieve = false;
                }
                if (!trusted) {
                    retrieve = true;
                    report(Phase::UnsafeRepair);
                    return;
                }
                local = inspect(root, stop, files, tag);
                local.game.platform = host.toStdString();
                auto repair = repairDecision(local.game.playable(), present, !saved.path.isEmpty());
                if (repair == Phase::UnsafeRepair || (!play && (repair == Phase::MissingArchive ||
                                                                repair == Phase::DamagedArchive))) {
                    if (!local.missing.isEmpty())
                        s.detail = local.missing.first().toStdString();
                    prior = local.game.fingerprint;
                    retrieve = true;
                    report(repair);
                    return;
                }
                if (repair == Phase::Installing && !local.missing.isEmpty() &&
                    local.game.blocker == Phase::Invalid) {
                    s.target = s.local;
                    if (unpack(saved.path, name, {}, &stop, {}, hash) != files)
                        throw Failure{Phase::Integrity};
                    local =
                        activate(store, local, saved.release, saved.path, hash, s, publish, stop);
                }
                if (!local.game.playable())
                    throw Failure{local.game.blocker, local.game.problem};
            } else if (!QDir(root)
                            .entryList(QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot)
                            .filter(QRegularExpression("^(?!\\.sa_modern_launcher$)"))
                            .isEmpty()) {
                throw Failure{Phase::Protected, root.toStdString()};
            }
            if (play && (!managed || prior.empty() || prior != local.game.fingerprint))
                throw Failure{Phase::Conflict, local.game.executable};
            prior = local.game.fingerprint;
            // Verify the installed archive against its original platform first.
            // New Apple Silicon releases may switch from arm64 to universal.
            if (prefs.build.empty() && compatibleBuilds().contains("macos-arm64") &&
                (!managed || remote.numeric() > version(local.game.tag)))
                remote = discoverAppleSilicon(meta);
            const bool changeBuild = managed && !play && !prefs.build.empty() &&
                                     prefs.build != host.toStdString() &&
                                     remote.numeric() >= version(local.game.tag);
            if (changeBuild)
                remote = discover(meta, q(prefs.build));
            auto action = play ? Phase::Starting : installDecision(managed, local.game, remote);
            if (changeBuild)
                action = remote.assetId ? Phase::Download : Phase::Unsupported;
            if (!managed && remote.tag.empty()) {
                auto packages = library.verified();
                std::vector<Release> choices;
                for (const auto &p : packages)
                    choices.push_back(p.release);
                auto selected = offlineRelease(choices, host.toStdString(), "");
                if (!selected) {
                    report(Phase::NoPackage);
                    return;
                }
                auto p = library.find(*selected);
                if (p.path.isEmpty())
                    throw Failure{Phase::Integrity};
                s.target = selected->tag;
                report(Phase::InstallingOffline);
                auto installed = activate(
                    store, local, *selected, p.path, p.digest, s,
                    [&](Snapshot state) {
                        if (state.phase != Phase::Installing)
                            publish(state);
                    },
                    stop);
                if (!sameSource(base, inspectSource(source, stop)))
                    throw Failure{Phase::Invalid};
                prior = installed.game.fingerprint;
                s.local = selected->tag;
                report(Phase::OfflineInstall);
                return;
            }
            if (action == Phase::Download) {
                s.build = remote.platform;
                s.target = remote.tag;
                s.operation = managed ? Operation::Update : Operation::Install;
                try {
                    auto p = acquire(library, store, remote, s, publish, stop);
                    if (stop)
                        throw Failure{Phase::Interrupted};
                    local = activate(store, local, remote, p.path, p.digest, s, publish, stop);
                    files = local.inventory;
                    tag = q(remote.tag);
                } catch (const Failure &) {
                    if (store.pending())
                        store.recover();
                    throw;
                }
            } else if (action != Phase::Starting) {
                report(action);
                return;
            }
            if (!sameSource(base, inspectSource(source, stop)) ||
                !inspect(root, stop, files, tag).game.playable() ||
                directoryIdentity(root) != store.rootIdentity)
                throw Failure{Phase::Conflict};
            if (stop)
                return;
            report(Phase::Starting);
            if (stop || (input.claimLaunch && !input.claimLaunch()))
                return;
            if (!launch(root, executable(), source,
                        prefs.options == Preferences::Options::Windowed))
                throw Failure{Phase::LaunchFailed};
            report(Phase::Done);
        } catch (Failure f) {
            s.detail = f.detail;
            if (!stop)
                report(f.phase);
        }
    };
}
} // namespace sa
