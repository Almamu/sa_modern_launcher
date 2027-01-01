#include "workflow.hpp"
#include "adapters/library.hpp"
#include "adapters/notes.hpp"
#include "adapters/platform/root.hpp"
#include "adapters/preferences.hpp"
#include "core/installation/file_plan.hpp"
#include <future>
namespace sa {
namespace {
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
bool sameRelease(const Release &a, const Release &b) {
    return a.tag == b.tag && a.platform == b.platform && a.asset == b.asset && a.id == b.id &&
           a.assetId == b.assetId && a.checksumsId == b.checksumsId &&
           (!a.size || a.size == b.size) &&
           (b.digest.empty() || a.digest.empty() || a.digest == b.digest);
}
struct Context {
    QString source;
    StoragePaths paths;
    Library library;
    Preferences prefs;
    Services services;
    NotesCache cache;
    std::shared_ptr<const Home> current;
    Phase phase = Phase::Idle;
    uint64_t generation = 0;

    Inspection installed(Store &store, Installed &state, const std::atomic_bool &stop) {
        const auto file = store.base + "/receipt.json";
        if (!QFileInfo::exists(file)) {
            // A rolled-back first install can leave empty parent directories. Never
            // adopt files, symlinks or junctions left by another installation.
            QDirIterator entries(
                store.root, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                QDirIterator::Subdirectories);
            while (entries.hasNext()) {
                auto entry = entries.nextFileInfo();
                auto path = QDir(store.root).relativeFilePath(entry.absoluteFilePath());
                if (path == ".sa_modern_launcher" || path.startsWith(".sa_modern_launcher/"))
                    continue;
                if (!entry.isDir() || entry.isSymLink() || entry.isJunction() || !directPath(entry))
                    throw Failure{Phase::Protected, path.toStdString()};
            }
            return {};
        }
        auto receipt = readJson(file);
        auto tag = receipt["tag"].toString(), build = receipt["platform"].toString(),
             hash = receipt["archive"].toString(), name = assetName(tag, build);
        auto files = receipt["files"].toObject();
        if (!version(tag.toStdString()) || !compatibleBuilds().contains(build) ||
            receipt["asset"] != name || !library.trusts(name, hash, files))
            throw Failure{Phase::UnsafeRepair};
        auto local = inspect(store.root, stop, files, tag);
        local.game.platform = build.toStdString();
        if (!local.game.playable() &&
            (local.game.blocker != Phase::Invalid || local.missing.empty()))
            throw Failure{local.game.blocker, local.game.problem};
        state = {{tag.toStdString(), name.toStdString(), "sha256:" + hash.toStdString(),
                  receipt["releaseId"].toVariant().toULongLong(),
                  receipt["assetId"].toVariant().toULongLong(), 0, 0, build.toStdString()},
                 local.game.fingerprint,
                 local.game.playable()};
        return local;
    }
    QString checksum(const Release &r, const std::atomic_bool &stop) {
        const auto url =
            QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases/assets/") +
            QString::number(r.checksumsId);
        auto sums = services.get ? services.get(url, stop, QDeadlineTimer(29000)).body
                                 : request(url, stop, QDeadlineTimer(29000));
        auto hash = "sha256:" + expectedDigest(sums, q(r.asset));
        if (!r.digest.empty() && q(r.digest) != hash)
            throw Failure{Phase::Integrity};
        return hash;
    }
    void mergeRemote(HomeInventory &inv, std::vector<Candidate> online,
                     const std::atomic_bool &stop) {
        for (auto &c : online) {
            if (stop)
                throw Failure{Phase::Interrupted};
            auto &r = c.release;
            auto differs = [&](const Release &local) {
                return local.asset == r.asset &&
                       (r.digest.empty() || local.id != r.id || local.assetId != r.assetId ||
                        local.digest != r.digest);
            };
            if (differs(inv.installed.release) ||
                std::any_of(inv.candidates.begin(), inv.candidates.end(),
                            [&](auto &p) { return p.saved && differs(p.release); })) {
                try {
                    auto exact = exactRelease(q(r.tag), q(r.platform), stop, services.get).release;
                    if (exact.size > (8ULL << 30))
                        throw Failure{Phase::Integrity};
                    if (!sameRelease(r, exact))
                        throw Failure{Phase::Changed};
                    r.digest = checksum(exact, stop).toStdString();
                } catch (Failure) {
                    // Do not attribute an unverifiable replacement to a historical copy.
                    inv.complete = false;
                    return;
                }
            }
        }
        inv.candidates.insert(inv.candidates.end(), online.begin(), online.end());
    }
    void prepare(Home &h, Snapshot &s, Request &input, Publish publish,
                 const std::atomic_bool &stop) {
        const auto &r = h.target.release;
        const auto root = paths.runtime;
        auto report = [&](Phase p) {
            s.phase = p;
            publish(s);
        };
        auto base = inspectSource(source, stop);
        if (base.identity != h.sourceIdentity ||
            directoryIdentity(root).toStdString() != h.rootIdentity)
            throw Failure{Phase::Changed};
        if (input.command != Command::Continue && input.command != Command::RetryAttempt &&
            std::any_of(base.assets.begin(), base.assets.end(),
                        [](auto &a) { return a.status == AssetStatus::Modified; })) {
            h.modified = true;
            return;
        }
        h.modified = false;
        if (h.rootIdentity.empty()) {
            ensureRuntime(root);
            h.rootIdentity = directoryIdentity(root).toStdString();
        }
        Lock lock(root);
        Store store(root);
        if (store.pending())
            throw Failure{Phase::Changed};
        Installed actual;
        auto local = installed(store, actual, stop);
        auto &old = h.inventory->installed;
        if (actual.release.digest != old.release.digest ||
            actual.release.asset != old.release.asset || actual.fingerprint != old.fingerprint ||
            actual.intact != old.intact ||
            (h.choice.tag.empty() && actual.release.numeric() > r.numeric()))
            throw Failure{Phase::Changed};
        try {
            report(Phase::Verifying);
            if (!h.target.installed) {
                SavedPackage package;
                if (h.target.saved) {
                    package = library.find(r, &stop);
                    if (package.path.isEmpty())
                        throw Failure{Phase::Changed};
                } else {
                    if (!h.target.remote || h.offline)
                        throw Failure{Phase::Changed};
                    auto exact = exactRelease(q(r.tag), q(r.platform), stop, services.get).release;
                    if (exact.size > (8ULL << 30))
                        throw Failure{Phase::Integrity};
                    if (!sameRelease(r, exact))
                        throw Failure{Phase::Changed};
                    if (exact.digest.empty())
                        exact.digest = checksum(exact, stop).toStdString();
                    if (!r.digest.empty() && r.digest != exact.digest)
                        throw Failure{Phase::Changed};
                    if (!QDir().mkpath(paths.archives) ||
                        directoryIdentity(paths.archives).isEmpty())
                        throw Failure{Phase::Permission};
                    auto space = [&](QString dir) {
                        return services.space ? services.space(dir)
                                              : QStorageInfo(dir).bytesAvailable();
                    };
                    auto shared =
                        QStorageInfo(root).device() == QStorageInfo(paths.archives).device();
                    requireSpace(exact.size + 4096, space(paths.archives));
                    requireSpace(exact.size * (shared ? 2 : 1) + 4096, space(root));
                    if (stop)
                        throw Failure{Phase::Interrupted};
                    store.prepare();
                    auto file = store.base + "/download";
                    auto sums = services.transfer(exact, file, s, publish, stop);
                    if (stop)
                        throw Failure{Phase::Interrupted};
                    report(Phase::Verifying);
                    package =
                        library.retain(exact, file, sums, expectedDigest(sums, q(exact.asset)));
                    // Keep the new proof even if staging fails. A retry should verify the
                    // retained bytes instead of transferring the same archive again.
                    auto retained = std::make_shared<HomeInventory>(*h.inventory);
                    retained->candidates.push_back(
                        {package.release, false, true, false, h.target.notes});
                    h.inventory = retained;
                    h.target.saved = true;
                    h.target.release.digest = package.release.digest;
                    if (h.target.notes)
                        cache.write(package.release, *h.target.notes);
                }
                if (stop)
                    throw Failure{Phase::Interrupted};
                if (!sameSource(base, inspectSource(source, stop)))
                    throw Failure{Phase::Changed};
                local = activate(store, local, package.release, package.path, package.digest, s,
                                 publish, stop);
                s.local = r.tag;
                // Publish the committed identity even when child creation fails.
                auto updated = std::make_shared<HomeInventory>(*h.inventory);
                updated->installed = {package.release, local.game.fingerprint, true};
                h.inventory = updated;
                h.target.saved = h.target.installed = true;
                h.target.release.digest = package.release.digest;
                for (auto *rows : {&h.rows, &h.copies})
                    for (auto &row : *rows) {
                        row.installed =
                            row.release.asset == r.asset &&
                            (row.release.digest.empty() || row.release.digest == r.digest);
                        if (row.installed)
                            row.saved = true;
                    }
                s.home = std::make_shared<Home>(h);
            }
        } catch (const Failure &) {
            // Recover our own journal under the same runtime lock. Never open a
            // different root after a path or lock failure.
            if (store.pending())
                store.recover();
            throw;
        }
        if (stop)
            throw Failure{Phase::Interrupted};
        if (!sameSource(base, inspectSource(source, stop)) ||
            directoryIdentity(root) != store.rootIdentity ||
            !inspect(root, stop, local.inventory, q(r.tag)).game.playable())
            throw Failure{Phase::Conflict};
        report(Phase::Starting);
        if (stop || !input.claimLaunch())
            throw Failure{Phase::Interrupted};
        if (!services.start(root, executable(), source,
                            prefs.options == Preferences::Options::Windowed))
            throw Failure{Phase::LaunchFailed};
        report(Phase::Done);
    }
    void run(Request input, Publish publish, const std::atomic_bool &stop);
};
void Context::run(Request input, Publish publish, const std::atomic_bool &stop) {
    const auto c = input.command;
    bool play = c == Command::Play || c == Command::PlayOffline || c == Command::RetryAttempt ||
                c == Command::Continue;
    bool browse = c == Command::Select || c == Command::RetryNotes;
    if ((play || browse) && (!current || !current->inventory || phase == Phase::Done))
        return;
    if (play &&
        (!input.home || input.home->inventory != current->inventory ||
         input.home->selection != current->selection || input.home->choice != current->choice ||
         !current->playable() || !input.claimLaunch ||
         (c == Command::Continue       ? phase != Phase::ConfirmAssets
          : c == Command::RetryAttempt ? !current->retryAttempt
                                       : ((phase != Phase::Ready && phase != Phase::Cancelled) ||
                                          current->offline != (c == Command::PlayOffline)))))
        return;
    Home h = (play || browse) ? *current : Home{};
    h.managedUpdates = paths.managedUpdates;
    h.retryAttempt = false;
    Snapshot s;
    s.runtime = paths.runtime.toStdString();
    s.installed = paths.mode == StorageMode::Installed;
    s.folder = s.source = source.toStdString();
    s.archives = paths.archives.toStdString();
    auto report = [&](Phase p) {
        if (p == Phase::Ready && h.sourceIdentity.empty())
            p = Phase::Invalid;
        s.phase = phase = p;
        s.home = current = std::make_shared<Home>(h);
        s.lookupFailed = h.offline;
        s.target = h.target.release.tag;
        s.build = h.target.release.platform;
        if (h.inventory)
            s.local = h.inventory->installed.release.tag;
        publish(s);
    };
    auto notes = [&] {
        auto &target = h.target;
        if (target.release.tag.empty())
            return;
        auto cached = cache.read(target.release);
        if (cached && target.notes && target.notes->status == NotesStatus::Failed)
            target.notes = cached;
        if (cached && target.notes && target.notes->status != NotesStatus::Cached) {
            auto live = target.notes;
            target.notes = cached;
            report(Phase::Ready);
            target.notes = live;
        }
        for (auto &copy : h.copies)
            if (!copy.notes)
                copy.notes = cache.read(copy.release);
        if (!target.notes)
            target.notes =
                cached ? cached : std::make_shared<Notes>(Notes{{}, {}, {}, NotesStatus::Failed});
        if (!stop)
            cache.write(target.release, *target.notes);
    };
    try {
        if (play) {
            s.home = current;
            s.target = h.target.release.tag;
            s.build = h.target.release.platform;
            s.local = h.inventory->installed.release.tag;
            s.lookupFailed = h.offline;
            phase = s.phase = Phase::Verifying;
            publish(s);
            prepare(h, s, input, publish, stop);
            if (h.modified)
                report(Phase::ConfirmAssets);
            else
                phase = Phase::Done;
            return;
        }
        if (browse && !h.pending) {
            ++h.selection;
            h.modified = false;
            if (c == Command::Select) {
                const auto &tag = input.choice.tag;
                if (!tag.empty() && std::none_of(h.rows.begin(), h.rows.end(),
                                                 [&](auto &v) { return v.release.tag == tag; })) {
                    report(Phase::Ready);
                    return;
                }
                h.saveFailed = false;
                if (tag != prefs.gameVersion) {
                    try {
                        saveChoice(paths, tag);
                    } catch (Failure) {
                        h.saveFailed = true;
                        report(Phase::Ready);
                        return;
                    }
                    prefs.gameVersion = tag;
                }
                h.reset = prefs.versionReset = prefs.versionSaveFailed = false;
                h.choice = input.choice;
                resolve(h);
                notes();
            } else {
                auto &t = h.target;
                try {
                    if (!t.remote || h.offline)
                        throw Failure{Phase::Timeout};
                    auto n = releaseNotes(t.release, stop, services.get);
                    if (stop)
                        return;
                    t.notes = std::make_shared<Notes>(n);
                    cache.write(t.release, n);
                } catch (Failure) {
                    if (!t.notes || t.notes->status != NotesStatus::Cached)
                        t.notes = std::make_shared<Notes>(Notes{{}, {}, {}, NotesStatus::Failed});
                }
            }
            if (!stop)
                report(Phase::Ready);
            return;
        }
        if (c == Command::Select && h.pending) {
            try {
                saveChoice(paths, input.choice.tag);
                prefs.gameVersion = input.choice.tag;
                prefs.versionSaveFailed = false;
            } catch (Failure) {
                prefs.versionSaveFailed = true;
            }
        }
        h = {};
        h.context = h.catalog = ++generation;
        h.selection = input.attempt;
        h.choice.tag = prefs.gameVersion;
        h.managedUpdates = paths.managedUpdates;
        h.reset = prefs.versionReset;
        h.saveFailed = prefs.versionSaveFailed;
        report(Phase::Checking);
        if (paths.runtime == source || source.startsWith(paths.runtime + "/") ||
            paths.archives == source || source.startsWith(paths.archives + "/"))
            throw Failure{Phase::Unsafe};
        auto builds = prefs.build.empty() ? compatibleBuilds() : QStringList{q(prefs.build)};
        auto lookup =
            std::async(std::launch::async, [&]() -> std::optional<std::vector<Candidate>> {
                try {
                    auto list = listReleases(builds, stop, services.get);
                    if (input.lookupFinished)
                        input.lookupFinished(true);
                    return list;
                } catch (Failure) {
                    if (input.lookupFinished)
                        input.lookupFinished(false);
                    return {};
                }
            });
        auto inv = std::make_shared<HomeInventory>();
        for (auto build : builds)
            inv->builds.push_back(build.toStdString());
        h.sourceIdentity = directoryIdentity(source).toStdString();

        if (QFileInfo::exists(paths.runtime) || QFileInfo(paths.runtime).isSymLink()) {
            if (directoryIdentity(paths.runtime).isEmpty())
                throw Failure{Phase::Unsafe};
            Lock lock(paths.runtime);
            Store store(paths.runtime);
            h.rootIdentity = store.rootIdentity.toStdString();
            if (store.pending()) {
                report(Phase::Restoring);
                store.recover();
            }
            installed(store, inv->installed, stop);
        }
        // Preview the untrusted index before hashing. These rows never enter the
        // verified inventory, and the pending view has no launch authority.
        auto index = library.pending(&stop);
        if (!index.isEmpty() || inv->installed.intact) {
            auto preview = std::make_shared<HomeInventory>(*inv);
            for (const auto &release : index)
                preview->candidates.push_back({release, false, true});
            h.inventory = preview;
            resolve(h);
            h.pending = true;
            h.offline = false;
            if (!h.target.release.tag.empty())
                h.target.notes = cache.read(h.target.release);
            report(Phase::Checking);
        }
        library.verified(
            &stop,
            [&](const SavedPackage &p) { inv->candidates.push_back({p.release, false, true}); },
            q(prefs.gameVersion));
        auto remote = lookup.get();
        if (stop)
            return;
        inv->complete = remote.has_value();
        if (remote)
            mergeRemote(*inv, std::move(*remote), stop);
        if (stop)
            return;
        h.pending = false;
        h.choice.digest.clear();
        h.inventory = inv;
        resolve(h);
        notes();
        if (!stop)
            report(h.sourceIdentity.empty() ? Phase::Invalid
                   : c == Command::Cancel   ? Phase::Cancelled
                                            : Phase::Ready);
    } catch (Failure e) {
        if (play) {
            h.retryAttempt = e.phase == Phase::Integrity || e.phase == Phase::LaunchFailed ||
                             e.phase == Phase::Space || e.phase == Phase::InstallFailed ||
                             e.phase == Phase::Timeout || e.phase == Phase::Stalled ||
                             e.phase == Phase::Interrupted || e.phase == Phase::Permission;
        }
        s.detail = e.detail;
        if (!stop)
            report(e.phase);
    }
}
} // namespace
Work workflow(QString source, StoragePaths paths, EvidenceStore evidence, Preferences prefs,
              Services services) {
    if (!services.start)
        services.start = launch;
    if (!services.transfer)
        services.transfer = download;
    auto ctx = std::make_shared<Context>(Context{source, paths, Library(paths.archives, evidence),
                                                 prefs, services, NotesCache(paths.cache)});
    return [ctx](Request request, Publish publish, const std::atomic_bool &stop) {
        ctx->run(request, publish, stop);
    };
}
} // namespace sa
