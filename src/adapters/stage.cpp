#include "core/installation/file_plan.hpp"
#include "update.hpp"
namespace sa {
Inspection apply(Store &store, const Inspection &old, const Release &r, Snapshot &s,
                 Publish publish, const std::atomic_bool &stop) {
    auto phase = [&](Phase p) {
        s.phase = p;
        publish(s);
    };
    phase(Phase::Installing);
    auto path = store.base + "/download";
    auto arch = q(old.game.platform);
    if (q(r.asset).contains("macos-universal"))
        arch = "macos-universal";
    if (q(r.asset).contains("macos-arm64"))
        arch = "macos-arm64";
    auto known = profile(q(r.tag), arch);
    auto hash = hashFile(path);
    if (!known.isEmpty() && known["digest"] != hash)
        throw Failure{Phase::Integrity};
    auto files = unpack(path, q(r.asset), {}, &stop);
    if ((!known.isEmpty() && known["files"].toObject() != files) || !files.contains(executable()))
        throw Failure{Phase::Integrity};
    for (auto key : {"data/script/main.scm", "data/script/script.img", "text/american.gxt",
                     "models/padbtns.txd"})
        if (!files.contains(key))
            throw Failure{Phase::Integrity};
    qint64 needed = 1024 * 1024;
    for (auto v : files)
        needed += v.toObject()["size"].toInteger();
    auto available = QStorageInfo(store.root).bytesAvailable();
    requireSpace(needed, available);
    if (unpack(path, q(r.asset), store.stage, &stop, store.root) != files)
        throw Failure{Phase::Integrity};
    Plan plan;
    for (auto key : files.keys()) {
        if (old.protectedPaths.contains(key.toLower()))
            continue;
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
    plan[bundle] = {fingerprint(store.root + "/" + bundle),
                    fingerprint(store.stage + "/" + bundle)};
#endif
    auto receipt = QString(".sa_modern_launcher/receipt.json");
    QDir().mkpath(store.stage + "/.sa_modern_launcher");
    saveJson(store.stage + "/" + receipt, {{"schema", 1},
                                           {"tag", q(r.tag)},
                                           {"platform", arch},
                                           {"archive", hash},
                                           {"files", files}});
    plan[receipt] = {fingerprint(store.root + "/" + receipt),
                     fingerprint(store.stage + "/" + receipt)};
    store.begin(plan);
    for (auto i = plan.begin(); i != plan.end(); ++i) {
        if (stop)
            throw Failure{Phase::Interrupted};
        if (!i->before.isEmpty())
            store.move(i.key(), true);
        store.move(i.key(), false);
    }
    phase(Phase::Verifying);
    for (auto i = plan.begin(); i != plan.end(); ++i)
        if (fingerprint(store.root + "/" + i.key()) != i->after)
            throw Failure{Phase::Integrity};
    auto result = inspect(store.root, stop, files, q(r.tag));
    if (!result.game.playable() || result.game.tag != r.tag)
        throw Failure{Phase::Integrity};
    store.commit();
    return result;
}
} // namespace sa
