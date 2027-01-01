#include "adapters/io.hpp"
namespace sa {
QJsonObject edition(QString, bool);
}
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    auto args = app.arguments();
    if (argc != 4) {
        qWarning() << "catalog_tool PC_ROOT PS2_ROOT OUTPUT";
        return 2;
    }
    auto out = args[3] + "/";
    try {
        for (auto dir : {"pc", "ps2"})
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
    } catch (Failure f) {
        qWarning() << int(f.phase) << q(f.detail);
        return 1;
    }
}
