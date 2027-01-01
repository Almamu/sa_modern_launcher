#include "adapters/update.hpp"
#include "../support/session_fixture.hpp"
#include "adapters/platform/root.hpp"
#include <QtCore>
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    if (argc == 2) {
        try {
            Lock l(app.arguments()[1]);
            return 0;
        } catch (Failure f) {
            return f.phase == Phase::Busy ? 2 : 1;
        }
    }
    QTemporaryDir d;
    CHECK(d.isValid());
#ifndef Q_OS_WIN
    auto permissions = QFile::permissions(d.path());
    CHECK(QFile::setPermissions(d.path(), QFile::ReadOwner | QFile::ExeOwner));
#endif
    auto run = [&] { return QProcess::execute(app.applicationFilePath(), {d.path() + "/."}); };
    {
        Lock l(d.path());
        CHECK(run() == 2);
    }
    CHECK(run() == 0);
#ifndef Q_OS_WIN
    CHECK(QFile::setPermissions(d.path(), permissions));
#endif
    auto root = QFileInfo(d.path()).canonicalFilePath();
    QTemporaryDir other;
    auto second = QFileInfo(other.path()).canonicalFilePath();
    {
        RootLocks pair({root, second});
        try {
            RootLocks reverse({second, root});
            CHECK(false);
        } catch (Failure e) {
            CHECK(e.phase == Phase::Busy);
        }
    }
    try {
        RootLocks duplicate({root, root});
        CHECK(false);
    } catch (Failure e) {
        CHECK(e.phase == Phase::Unsafe);
    }
    Store store(root);
    CHECK(!store.pending());
    store.prepare();
    store.recover();
    CHECK(!store.pending());
    auto owner = store.base + "/owner.json";
    saveJson(owner, {{"app", "sa_modern_launcher"}, {"schema", 1}, {"root", root}});
    CHECK(!store.pending());
    for (const auto &bad : {QJsonObject{}, QJsonObject{{"app", "sa_modern_launcher"},
                                                       {"schema", 1},
                                                       {"root", root + "/elsewhere"}}}) {
        saveJson(owner, bad);
        try {
            store.validate();
            CHECK(false);
        } catch (Failure f) {
            CHECK(f.phase == Phase::RecoveryFailed);
        }
    }
    return 0;
}
