#include "../support/package_fixture.hpp"
#include "adapters/transfer.hpp"
using namespace sa;
int main() {
    fixture::Installation f;
    auto dest = f.root + "/export";
    CHECK(QDir().mkdir(dest));
    auto source = f.root + "/payload";
    fixture::write(source + "/launcher", "launcher");
    fixture::write(source + "/secret", "private");
    QMap<QString, QString> selected{{"launcher", hashFile(source + "/launcher")}};
    std::atomic_bool cancelled = true;
    try {
        publishTree(source, dest, selected, cancelled);
        CHECK(false);
    } catch (Failure) {
    }
    CHECK(QDir(dest).isEmpty());
    cancelled = false;
    fixture::write(dest + "/foreign", "private");
    try {
        publishTree(source, dest, selected, cancelled);
        CHECK(false);
    } catch (Failure) {
    }
    CHECK(QFile::remove(dest + "/foreign"));
    try {
        publishTree(source, source + "/nested", selected, cancelled);
        CHECK(false);
    } catch (Failure) {
    }
    try {
        publishTree(source, dest, selected, cancelled, [&](QString) {
            CHECK(QDir().rename(dest, dest + ".moved"));
            CHECK(QDir().mkdir(dest));
        });
        CHECK(false);
    } catch (Failure e) {
        CHECK(e.phase == Phase::Protected);
    }
    CHECK(QDir(dest).isEmpty());
    CHECK(QDir(dest + ".moved").isEmpty());
    for (int i = 1; i <= 3; i++) {
        fixture::Package p(source + "/Archives/" + QString::number(i), QString("v8.9.%1").arg(i),
                           platform());
        auto key = QDir(source).relativeFilePath(p.path);
        selected[key] = p.digest;
    }
    publishTree(source, dest, selected, cancelled);
    for (auto key : selected.keys())
        CHECK(hashFile(dest + "/" + key) == selected[key]);
    CHECK(!QFileInfo::exists(dest + "/secret"));
    CHECK(QFileInfo::exists(source + "/secret"));
    return 0;
}
