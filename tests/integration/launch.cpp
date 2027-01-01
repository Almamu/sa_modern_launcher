#include "../support/session_fixture.hpp"
#include "adapters/io.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir d(QDir::tempPath() + "/game spaces-XXXXXX"), other;
    auto root = QFileInfo(d.path()).canonicalFilePath();
    auto exe = QFileInfo(app.arguments()[1]).fileName();
    auto source = QFileInfo(other.path()).canonicalFilePath() + "/Modified data";
    CHECK(QDir().mkpath(source));
    QFile decoy(source + "/" + exe);
    CHECK(decoy.open(QFile::WriteOnly));
    decoy.write("manual");
    decoy.close();
    CHECK(!launch(root, exe, source));
    CHECK(QFile::copy(app.arguments()[1], root + "/" + exe));
    qputenv("GTASA_DATA", "outside");
    CHECK(launch(root, exe, source));
    QFile f(source + "/handoff.txt");
    for (int i = 0; i < 200 && !f.size(); i++)
        QThread::msleep(10);
    CHECK(f.open(QFile::ReadOnly));
    auto line = f.readAll();
    CHECK(line.count('\n') == 1);
    CHECK(line.contains((root + "/" + exe).toUtf8()));
    CHECK(line.startsWith(source.toUtf8() + "|"));
    CHECK(!QFile::exists(root + "/handoff.txt"));
#ifndef Q_OS_WIN
    CHECK(line.contains("--data|" + source.toUtf8()));
#endif
    CHECK(qgetenv("GTASA_DATA") == "outside");
    CHECK(!line.contains("outside"));
}
