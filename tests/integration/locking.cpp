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
}
