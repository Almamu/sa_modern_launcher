#include <QCoreApplication>
#include <QDir>
#include <QFile>
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QFile f("handoff.txt");
    if (!f.open(QFile::Append))
        return 1;
    f.write(QDir::currentPath().toUtf8() + "|" + app.applicationFilePath().toUtf8() + "|" +
            app.arguments().mid(1).join("|").toUtf8() + "|" + qgetenv("GTASA_DATA") + "\n");
}
