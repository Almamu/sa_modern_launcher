#include "../support/session_fixture.hpp"
#include "adapters/io.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir d(QDir::tempPath() + "/game spaces-XXXXXX"), other;
    auto root = QFileInfo(d.path()).canonicalFilePath();
    auto exe = QFileInfo(app.arguments()[1]).fileName();
    CHECK(!launch(root, exe));
    CHECK(QFile::copy(app.arguments()[1], root + "/" + exe));
    qputenv("GTASA_DATA", "outside");
    CHECK(launch(root, exe));
    QFile f(root + "/handoff.txt");
    for (int i = 0; i < 200 && !f.size(); i++)
        QThread::msleep(10);
    CHECK(f.open(QFile::ReadOnly));
    auto line = f.readAll();
    CHECK(line.startsWith(QFileInfo(root).canonicalFilePath().toUtf8() + "|"));
    CHECK(!QFile::exists(other.path() + "/handoff.txt"));
#ifndef Q_OS_WIN
    CHECK(line.contains("--data|" + root.toUtf8()));
#endif
    CHECK(qgetenv("GTASA_DATA") == "outside");
    CHECK(!line.contains("outside"));
}
