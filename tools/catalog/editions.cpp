#include "adapters/io.hpp"
#include "core/catalog/compatibility.hpp"
namespace sa {
QJsonObject edition(QString root, bool disc) {
    root = QFileInfo(root).canonicalFilePath();
    if (root.isEmpty())
        throw Failure{Phase::Invalid};
    QDir base(root);
    if (!base.exists() || !(disc ? base.exists("SLES_525.41") : base.exists("data/gta.dat")))
        throw Failure{Phase::Invalid};
    QJsonObject files;
    QDirIterator it(root, QDir::Files | QDir::NoSymLinks, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        auto full = it.next();
        auto src = base.relativeFilePath(full);
        auto key = src.toLower();
        auto group = QString::fromStdString(discGroup(key.toStdString()));
        if (disc && group.isEmpty())
            continue;
        if (!disc &&
            !QStringList{"data", "models", "audio", "text", "movies", "anim"}.contains(
                key.section('/', 0, 0)) &&
            !QStringList{"stream.ini", "gta_sa.exe", "eax.dll", "ogg.dll", "vorbis.dll",
                         "vorbisfile.dll"}
                 .contains(key))
            continue;
        if (!safeName(key) || files.contains(key))
            throw Failure{Phase::Unsafe, key.toStdString()};
        auto digest = hashFile(full);
        if (digest.isEmpty())
            throw Failure{Phase::Invalid};
        bool required = key.contains('/') && !disc;
        files[key] = QJsonObject{{"source", src},
                                 {"destination", disc ? key : src},
                                 {"size", it.fileInfo().size()},
                                 {"digest", digest},
                                 {"group", group},
                                 {"required", required},
                                 {"policy", disc ? "preserve"
                                            : key.startsWith("data/") || key.startsWith("text/")
                                                ? "copy"
                                                : "validate"}};
    }
    if (!files.contains("models/gta3.img") || !files.contains("models/gta_int.img"))
        throw Failure{Phase::Invalid};
    return files;
}
} // namespace sa
