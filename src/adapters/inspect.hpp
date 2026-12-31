#pragma once
#include "io.hpp"
namespace sa {
struct Inspection {
    LocalGame game;
    QMap<QString, QString> owned;
    QSet<QString> protectedPaths;
    QJsonObject inventory;
};
QJsonObject profile(QString tag, QString arch);
Inspection inspect(QString root, const std::atomic_bool &stop, QJsonObject target = {},
                   QString tag = {});
// Only an exact embedded profile authorizes replacement. A receipt is local input.
inline bool trustedInventory(const QJsonObject &reviewed, const QJsonObject &candidate) {
    return !reviewed.isEmpty() && reviewed == candidate;
}
bool matchesInstalled(const QString &root, const QString &path, const QJsonObject &expected);
bool directPath(const QFileInfo &info);
QString digestAt(QString root, QString relative);
} // namespace sa
