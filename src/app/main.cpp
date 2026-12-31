#include "desktop/window.hpp"
#include "runtime/runner.hpp"
#include "runtime/workflow.hpp"
#include <QApplication>
#include <QDir>
#include <QFileInfo>
using namespace sa;
int main(int argc, char **argv) {
    auto root = QFileInfo(QDir::currentPath()).canonicalFilePath();
    QApplication app(argc, argv);
    Window window;
    auto work = workflow(root);
    Runner runner(work, [&](Snapshot s) {
        if (s.phase == Phase::Done)
            app.quit();
        else
            window.render(s);
    });
    window.send = [&](Command c) {
        runner.send(c);
        if (c == Command::Close)
            app.quit();
    };
    Snapshot initial;
    initial.phase = Phase::Checking;
    window.render(initial);
    window.show();
    runner.send(Command::Start);
    return app.exec();
}
