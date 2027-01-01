#pragma once
#include "host_fixture.hpp"
#include "home_catalog.hpp"
#include "runtime/workflow.hpp"
#include "adapters/preferences.hpp"

namespace fixture {
using namespace sa;
struct Flow : HomeHost {
    Snapshot last;
    QList<SavedPackage> available;
    quint64 bytes = 0, attempt = 0;
    int claims = 0;
    bool offline = false, change = false, failStart = false, corrupt = false;
    qint64 space = 1LL << 40;
    Work run;
    std::function<void(Snapshot)> onEvent;
    explicit Flow(QString childPath) : HomeHost(childPath) { reopen(); }
    void reopen() {
        Services services;
        services.get = [&](QString url, const std::atomic_bool &, QDeadlineTimer) {
            if (offline)
                throw Failure{Phase::Timeout};
            QJsonArray rows;
            for (const auto &p : available) {
                auto r = p.release;
                auto row = HomeCatalog::release(r.id, q(r.tag), q(r.platform));
                auto assets = row["assets"].toArray();
                auto a = assets.first().toObject();
                a["size"] = qint64(r.size);
                a["digest"] = q(r.digest);
                assets[0] = a;
                row["assets"] = assets;
                rows.append(row);
                if (url.endsWith("/tags/" + q(r.tag))) {
                    if (change)
                        row["id"] = 999;
                    return MetadataResponse{QJsonDocument(row).toJson(), {}};
                }
                if (url.endsWith("/assets/" + QString::number(r.checksumsId)))
                    return MetadataResponse{p.sums, {}};
            }
            CHECK(url == HomeCatalog::page(1));
            return MetadataResponse{QJsonDocument(rows).toJson(), {}};
        };
        services.transfer = [&](const Release &r, QString file, Snapshot &s, Publish publish,
                                const std::atomic_bool &stop) {
            for (auto &p : available)
                if (r.assetId == p.release.assetId) {
                    s.phase = Phase::Download;
                    publish(s);
                    if (stop)
                        throw Failure{Phase::Interrupted};
                    CHECK(QFile::copy(p.path, file));
                    bytes += r.size;
                    if (corrupt)
                        CHECK(QFile::resize(file, 8));
                    return p.sums;
                }
            throw Failure{Phase::Integrity};
        };
        services.start = [&](QString root, QString exe, QString data, bool windowed) {
            CHECK(root == paths.runtime && data == source && windowed);
            return !failStart && launch(root, exe, data, windowed);
        };
        services.space = [&](QString) { return space; };
        auto p = loadPreferences(paths);
        p.options = Preferences::Options::Windowed;
        run = workflow(source, paths, trust(), p, services);
    }
    void send(Command c, Choice choice = {}, const std::atomic_bool &stop = false) {
        Request input{c, ++attempt, {}, {}, last.home, choice};
        if (c == Command::Play || c == Command::PlayOffline || c == Command::Continue ||
            c == Command::RetryAttempt)
            input.claimLaunch = [&] {
                ++claims;
                return true;
            };
        run(
            input,
            [&](Snapshot s) {
                last = s;
                if (onEvent)
                    onEvent(s);
            },
            stop);
    }
    void play() {
        send(last.home->offline ? Command::PlayOffline : Command::Play);
        if (last.phase == Phase::ConfirmAssets)
            send(Command::Continue);
    }
};
} // namespace fixture
