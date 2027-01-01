#pragma once
#include "adapters/update.hpp"
#include "session_fixture.hpp"

namespace fixture {
inline void write(const QString &path, const QByteArray &bytes) {
    CHECK(QDir().mkpath(QFileInfo(path).absolutePath()));
    QFile file(path);
    CHECK(file.open(QIODevice::WriteOnly));
    CHECK(file.write(bytes) == bytes.size());
    CHECK(file.flush());
}
enum class State { Base, Manual, Managed, Damaged, Interrupted };
struct Installation {
    QTemporaryDir directory;
    QString root = QFileInfo(directory.path()).canonicalFilePath();
    QString source = root + "/Player files", library = root + "/Archives",
            runtime = root + "/Game/Runtime";
    explicit Installation(State state = State::Base) {
        CHECK(directory.isValid() && !root.isEmpty());
        write(source + "/models/gta3.img", "player");
        write(source + "/data/gta.dat", "modified");
        if (state == State::Manual)
            write(source + "/" + sa::executable(), "manual");
        if (state == State::Base || state == State::Manual)
            return;
        CHECK(QDir().mkpath(library));
        write(runtime + "/data/gta.dat", "release");
        if (state != State::Damaged)
            write(runtime + "/" + sa::executable(), "game");
        if (state == State::Interrupted)
            sa::Store(runtime).prepare();
    }
};
} // namespace fixture
