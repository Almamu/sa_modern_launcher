#include "core/installation/file_plan.hpp"
#include "update.hpp"
namespace sa {
Inspection apply(Store &store, const Inspection &old, const Release &r, Snapshot &s,
                 Publish publish, const std::atomic_bool &stop) {
    return activate(store, old, r, store.base + "/download", q(r.digest).mid(7), s, publish, stop);
}
Inspection activate(Store &store, const Inspection &old, const Release &r, QString path,
                    QString hash, Snapshot &s, Publish publish, const std::atomic_bool &stop) {
    if (hash.size() != 64 || (!r.digest.empty() && q(r.digest) != "sha256:" + hash))
        throw Failure{Phase::Integrity};
    if (!store.pending())
        store.prepare();
    auto arch = q(r.platform.empty() ? old.game.platform : r.platform);
    if (arch.isEmpty())
        arch = platform();
    const bool sameRevision = old.game.tag == r.tag && q(old.game.platform) == arch &&
                              readJson(store.base + "/receipt.json")["archive"] == hash;
    s.operation = old.game.tag.empty() ? Operation::Install
                                      : sameRevision ? Operation::Repair : Operation::Update;
    auto phase = [&](Phase p) {
        s.phase = p;
        publish(s);
    };
    phase(Phase::Installing);
    if (q(r.asset) != assetName(q(r.tag), arch))
        throw Failure{Phase::Integrity};
    auto files = unpack(path, q(r.asset), {}, &stop, {}, hash);
    if (!files.contains(executable()))
        throw Failure{Phase::Integrity};
    qint64 needed = 1024 * 1024;
    for (auto v : files)
        needed += v.toObject()["size"].toInteger();
    auto available = QStorageInfo(store.root).bytesAvailable();
    requireSpace(needed, available);
    if (unpack(path, q(r.asset), store.stage, &stop, store.root, hash) != files)
        throw Failure{Phase::Integrity};
    Plan plan;
    for (auto key : files.keys()) {
        if (key.startsWith("gtasa-pc.app/"))
            continue;
        auto actual = fingerprint(store.root + "/" + key);
        auto target = files.value(key).toObject()["digest"].toString();
        if (key.endsWith("/sa.ini", Qt::CaseInsensitive) ||
            key.compare("sa.ini", Qt::CaseInsensitive) == 0 ||
            key.endsWith(".b", Qt::CaseInsensitive) ||
            key.startsWith("sa_modern_launcher", Qt::CaseInsensitive))
            throw Failure{Phase::Protected, key.toStdString()};
        auto action = fileAction(actual.toStdString(), old.owned.value(key).toStdString(),
                                 target.toStdString());
        if (action == Action::Block)
            throw Failure{Phase::Protected, key.toStdString()};
        if (action != Action::Skip)
            plan[key] = {actual, target};
    }
#ifdef Q_OS_MACOS
    auto bundle = QString("gtasa-pc.app");
    QDirIterator entries(store.root + "/" + bundle, QDir::Files | QDir::Hidden | QDir::System,
                         QDirIterator::Subdirectories);
    while (entries.hasNext()) {
        auto rel = QDir(store.root).relativeFilePath(entries.next());
        if (!old.owned.contains(rel) || old.owned.value(rel) != digestAt(store.root, rel))
            throw Failure{Phase::Protected, rel.toStdString()};
    }
    const auto previousBundle = fingerprint(store.root + "/" + bundle);
    const auto nextBundle = fingerprint(store.stage + "/" + bundle);
    if (previousBundle != nextBundle)
        plan[bundle] = {previousBundle, nextBundle};
#endif
    for (auto i = old.owned.cbegin(); i != old.owned.cend(); ++i) {
        if (files.contains(i.key()) || i.key().startsWith("gtasa-pc.app/"))
            continue;
        if (fingerprint(store.root + "/" + i.key()) != i.value())
            throw Failure{Phase::Protected, i.key().toStdString()};
        plan[i.key()] = {i.value(), {}};
    }
    auto receipt = QString(".sa_modern_launcher/receipt.json");
    QDir().mkpath(store.stage + "/.sa_modern_launcher");
    saveJson(store.stage + "/" + receipt, {{"schema", 2},
                                           {"releaseId", QString::number(r.id)},
                                           {"assetId", QString::number(r.assetId)},
                                           {"asset", q(r.asset)},
                                           {"tag", q(r.tag)},
                                           {"platform", arch},
                                           {"archive", hash},
                                           {"files", files}});
    // Recovery needs the receipt as proof for every newly created path, even if a
    // same-version repair leaves the receipt unchanged.
    plan[receipt] = {fingerprint(store.root + "/" + receipt),
                     fingerprint(store.stage + "/" + receipt)};
    store.begin(plan);
    for (auto i = plan.begin(); i != plan.end(); ++i) {
        if (stop)
            throw Failure{Phase::Interrupted};
        if (i->before == i->after)
            continue;
        if (!i->before.isEmpty())
            store.move(i.key(), true);
        if (!i->after.isEmpty())
            store.move(i.key(), false);
    }
    phase(Phase::Verifying);
    for (auto i = plan.begin(); i != plan.end(); ++i)
        if (fingerprint(store.root + "/" + i.key()) != i->after)
            throw Failure{Phase::Integrity};
    auto result = inspect(store.root, stop, files, q(r.tag));
    if (!result.game.playable() || result.game.tag != r.tag)
        throw Failure{Phase::Integrity};
    result.game.platform = arch.toStdString();
    if (stop)
        throw Failure{Phase::Interrupted};
    store.commit();
    return result;
}
} // namespace sa
