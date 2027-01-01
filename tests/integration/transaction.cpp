#include "../support/session_fixture.hpp"
#include "adapters/update.hpp"
using namespace sa;
#include <archive.h>
#include <archive_entry.h>
static void package(QString platform, QString leaf, bool valid) {
    QTemporaryDir d;
    auto name = assetName("v1.0.0", platform);
    auto full = d.filePath(name);
    auto tar = name.endsWith(".tar.xz");
    auto wrapper = platform.startsWith("macos") ? QString{} : name.chopped(tar ? 7 : 4) + "/";
    auto a = archive_write_new();
    if (tar) {
        CHECK(archive_write_add_filter_xz(a) == ARCHIVE_OK);
        CHECK(archive_write_set_format_pax_restricted(a) == ARCHIVE_OK);
    } else
        CHECK(archive_write_set_format_zip(a) == ARCHIVE_OK);
    QFile f(full);
    CHECK(f.open(QFile::WriteOnly));
    CHECK(archive_write_open_fd(a, f.handle()) == ARCHIVE_OK);
    auto e = archive_entry_new();
    archive_entry_set_pathname(e, (wrapper + leaf).toUtf8().constData());
    archive_entry_set_size(e, 1);
    archive_entry_set_filetype(e, AE_IFREG);
    archive_entry_set_perm(e, 0755);
    CHECK(archive_write_header(a, e) == ARCHIVE_OK);
    CHECK(archive_write_data(a, "x", 1) == 1);
    archive_entry_free(e);
    CHECK(archive_write_close(a) == ARCHIVE_OK);
    archive_write_free(a);
    f.close();
    try {
        auto files = unpack(full, name);
        CHECK(valid);
        CHECK(files.contains(leaf));
    } catch (Failure error) {
        CHECK(!valid);
        CHECK(error.phase == Phase::Unsafe);
    }
}
static void recoverBundle(bool badInventory) {
    QTemporaryDir d;
    auto root = QFileInfo(d.path()).canonicalFilePath();
    Store store(root);
    store.prepare();
    const QString bundle = "gtasa-pc.app", receipt = ".sa_modern_launcher/receipt.json";
    QJsonObject inventory;
    for (auto relative : {"Contents/MacOS/gtasa-pc", "Contents/Info.plist"}) {
        const auto key = bundle + "/" + relative;
        const auto path = store.stage + "/" + key;
        CHECK(QDir().mkpath(QFileInfo(path).absolutePath()));
        QFile file(path);
        CHECK(file.open(QFile::WriteOnly));
        CHECK(file.write("fixture") == 7);
        file.close();
        inventory[key] = QJsonObject{{"digest", fingerprint(path)}};
    }
    if (badInventory)
        inventory.remove(bundle + "/Contents/Info.plist");
    CHECK(QDir().mkpath(store.stage + "/.sa_modern_launcher"));
    saveJson(store.stage + "/" + receipt, {{"files", inventory}});
    const auto hash = fingerprint(store.stage + "/" + bundle);
    store.begin({{receipt, {{}, fingerprint(store.stage + "/" + receipt)}},
                 {bundle, {{}, hash}}});
    store.move(receipt, false);
    store.move(bundle, false);
    try {
        store.recover();
        CHECK(!badInventory && !store.pending());
        CHECK(!QFileInfo::exists(root + "/" + bundle));
    } catch (Failure e) {
        CHECK(badInventory && e.phase == Phase::RecoveryFailed);
        CHECK(fingerprint(root + "/" + bundle) == hash);
    }
}
int main() {
    recoverBundle(false);
    recoverBundle(true);
    package("windows-x64", "gta_sa.exe", true);
    package("linux-x86-64", "gta_sa", true);
    package("macos-universal", "gtasa-pc.app/Contents/MacOS/gtasa-pc", true);
    package("windows-x64", "../outside", false);
    requireSpace(1234, 1234);
    try {
        requireSpace(1234, 1233);
        return 1;
    } catch (Failure e) {
        CHECK(e.phase == Phase::Space);
        CHECK(e.detail == "1");
    }
    {
        QTemporaryDir d;
        Store store(QFileInfo(d.path()).canonicalFilePath());
        store.prepare();
        QFile f(d.filePath("save.b"));
        CHECK(f.open(QFile::WriteOnly));
        f.write("save");
        f.close();
        auto hash = hashFile(f.fileName());
        store.begin({{"save.b", {"", hash}}});
        try {
            store.recover();
            return 1;
        } catch (Failure f) {
            CHECK(f.phase == Phase::RecoveryFailed);
        }
        CHECK(hashFile(f.fileName()) == hash);
    }
    for (int crash = 0; crash <= 10; crash++) {
        QTemporaryDir d;
        auto root = QFileInfo(d.path()).canonicalFilePath();
        Store store(root);
        store.prepare();
        auto put = [](QString path, QByteArray data) {
            QFile f(path);
            CHECK(f.open(QFile::WriteOnly));
            CHECK(f.write(data) == data.size());
        };
        put(root + "/other", "neighbor");
        auto neighbor = hashFile(root + "/other");
        put(root + "/retained.zip", "verified");
        const auto retained = hashFile(root + "/retained.zip");
        put(root + "/datafile", "before");
        put(store.stage + "/datafile", "after");
        auto old = hashFile(root + "/datafile");
        auto fresh = hashFile(store.stage + "/datafile");
        if (crash == 8) {
            store.recover();
            store.recover();
            CHECK(!store.pending());
            CHECK(hashFile(root + "/datafile") == old);
            continue;
        }
        store.begin({{"datafile", {old, fresh}}});
        // Emulate termination between the filesystem operation and journal flush.
        if (crash == 5)
            safeMove(root, root + "/datafile", store.backup + "/datafile");
        else if (crash >= 1)
            store.move("datafile", true);
        if (crash == 6)
            safeMove(root, store.stage + "/datafile", root + "/datafile");
        else if (crash >= 2 && crash != 5)
            store.move("datafile", false);
        if (crash >= 9) {
            safeMove(root, root + "/datafile", store.stage + "/datafile");
            if (crash == 10)
                safeMove(root, store.backup + "/datafile", root + "/datafile");
        }
        if (crash == 7) {
            auto path = store.base + "/journal.json";
            auto journal = readJson(path);
            journal["phase"] = "committed";
            saveJson(path, journal);
        }
        if (crash == 3)
            put(root + "/datafile", "user");
        if (crash == 4)
            store.commit();
        try {
            store.recover();
            CHECK(crash != 3);
            store.recover();
            CHECK(!store.pending());
            CHECK(hashFile(root + "/other") == neighbor);
            CHECK(hashFile(root + "/retained.zip") == retained);
            CHECK(hashFile(root + "/datafile") == ((crash == 4 || crash == 7) ? fresh : old));
        } catch (Failure f) {
            CHECK(crash == 3);
            CHECK(f.phase == Phase::RecoveryFailed);
            CHECK(hashFile(store.backup + "/datafile") == old);
        }
    }
    QTemporaryDir d;
    auto root = QFileInfo(d.path()).canonicalFilePath() + "/runtime";
    CHECK(QDir().mkdir(root));
    Store stale(root);
    stale.prepare();
    CHECK(QDir().rename(root, root + ".old"));
    CHECK(QDir().mkdir(root));
    CHECK(QDir().rename(root + ".old/.sa_modern_launcher", stale.base));
    try {
        stale.recover();
        CHECK(false);
    } catch (Failure f) {
        CHECK(f.phase == Phase::RecoveryFailed);
    }
    return 0;
}
