#include "../support/session_fixture.hpp"
#include "adapters/inspect.hpp"
#include "core/validation/integrity.hpp"
namespace sa {
QJsonObject edition(QString, bool);
}
using namespace sa;
int main() {
    QTemporaryDir d;
    auto path = d.path() + "/file";
    QFile f(path);
    CHECK(f.open(QFile::WriteOnly));
    f.write("abc");
    f.close();
    auto digest = hashFile(path);
    CHECK(digest == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(hashFile(path) == digest);
    CHECK(hashFile(path + "missing").isEmpty());
    CHECK(!safeName("../escape"));
    CHECK(!safeName("aux.dat"));
    CHECK(!safeName("C:/x"));

    auto root = d.path();
    QDir().mkpath(root + "/models");
    QDir().mkpath(root + "/data");
    try {
        edition(root, false);
        return 1;
    } catch (Failure f) {
        CHECK(f.phase == Phase::Invalid);
    }
    for (auto name : {"models/gta3.img", "models/gta_int.img", "data/gta.dat"})
        CHECK(QFile::copy(path, root + "/" + name));
    auto a = edition(root, false);
    for (auto leaf : {"extra.txd", "extra.dff", "plugin.asi", "save.b", "private.ini"}) {
        QFile extra(root + "/" + leaf);
        CHECK(extra.open(QFile::WriteOnly));
        CHECK(extra.write("MZ") == 2);
    }
    CHECK(!a.contains("extra.txd"));
    CHECK(!a.contains("plugin.asi"));
    CHECK(edition(root, false) == a);
    CHECK(!trustedInventory({}, {}));
    CHECK(!trustedInventory(a, readJson(root + "/missing-receipt.json")["files"].toObject()));
    auto forged = a;
    forged["other.ini"] = a["data/gta.dat"];
    saveJson(root + "/receipt.json", {{"files", forged}});
    CHECK(!trustedInventory(a, readJson(root + "/receipt.json")["files"].toObject()));
    CHECK(trustedInventory(a, a));
    CHECK(a["data/gta.dat"].toObject()["digest"] == digest);
    CHECK(a["data/gta.dat"].toObject()["size"] == 3);
    CHECK(!matches({digest.toStdString(), 4}, 3, digest.toStdString()));
    CHECK(!matches({digest.toStdString(), 3}, 3, "forged"));
    if (QFile::copy(path, root + "/data/GTA.DAT")) {
        try {
            edition(root, false);
            return 1;
        } catch (Failure f) {
            CHECK(f.phase == Phase::Unsafe);
        }
    }
    return 0;
}
