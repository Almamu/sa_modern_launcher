#include "adapters/io.hpp"
namespace sa {
QJsonObject edition(QString, bool);
}
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    auto args = app.arguments();
    if (argc != 5) {
        qWarning() << "catalog_tool PC_ROOT PS2_ROOT RELEASES OUTPUT";
        return 2;
    }
    auto out = args[4] + "/";
    try {
        if (!QDir(args[3]).exists() || QDir(args[3]).entryList({"v*"}, QDir::Dirs).isEmpty())
            throw Failure{Phase::Invalid};
        for (auto dir : {"pc", "ps2", "releases"})
            QDir().mkpath(out + dir);
        QJsonObject index{{"schema", 1}};
        for (bool disc : {false, true}) {
            auto id = disc ? "ps2/sles-52541-1.03" : "pc/1.0-us";
            auto files = edition(args[disc ? 2 : 1], disc);
            if (disc) {
                QFile config(args[2] + "/SYSTEM.CNF");
                if (!config.open(QFile::ReadOnly))
                    throw Failure{Phase::Invalid};
                auto text = config.readAll();
                if (!text.contains("SLES_525.41") || !text.contains("1.03"))
                    throw Failure{Phase::Invalid};
            } else {
                for (auto key : {"data/script/main.scm", "data/script/script.img",
                                 "text/american.gxt", "gta_sa.exe"})
                    if (!files.contains(key))
                        throw Failure{Phase::Invalid};
            }
            qInfo() << id << files.size();
            saveJson(out + id + ".json", files);
            index[id] = QJsonObject{{"path", QString(id) + ".json"},
                                    {"platform", disc ? "PS2" : "PC"},
                                    {"revision", disc ? "SLES-52541 1.03" : "1.0 US"},
                                    {"depends", disc ? "pc/1.0-us" : ""}};
        }
        saveJson(out + "editions.json", index);
        for (auto tag : QDir(args[3]).entryList({"v*"}, QDir::Dirs)) {
            if (!version(tag.toStdString()))
                throw Failure{Phase::Integrity};
            auto root = args[3] + "/" + tag + "/";
            QFile sum(root + "SHA256SUMS");
            if (!sum.open(QFile::ReadOnly))
                throw Failure{Phase::Integrity};
            auto sums = sum.readAll();
            auto m = readJson(root + "meta.json");
            QJsonObject catalog;
            for (auto platform : {"linux-x86-64", "linux-i386", "linux-aarch64", "windows-x86",
                                  "windows-x64", "macos-arm64", "macos-universal"}) {
                auto release = discover(m, platform);
                if (!release.assetId)
                    continue;
                auto name = q(release.asset);
                auto digest = expectedDigest(sums, name);
                if (tag != q(release.tag) || digest != hashFile(root + name) ||
                    (!release.digest.empty() && q(release.digest) != "sha256:" + digest))
                    throw Failure{Phase::Integrity};
                auto files = unpack(root + name, name);
                qInfo() << name << files.size();
                catalog[platform] =
                    QJsonObject{{"asset", name}, {"digest", digest}, {"files", files}};
            }
            if (catalog.isEmpty())
                throw Failure{Phase::Integrity};
            saveJson(out + "releases/" + tag + ".json", catalog);
        }
    } catch (Failure f) {
        qWarning() << int(f.phase) << q(f.detail);
        return 1;
    }
}
