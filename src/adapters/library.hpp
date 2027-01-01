#pragma once
#include "platform/trust.hpp"
#include "update.hpp"
namespace sa {
struct SavedPackage {
    Release release;
    QString path, digest;
    QByteArray sums;
    QJsonObject inventory;
};
class Library {
    QString root;
    EvidenceStore evidence;
    QHash<QString, QByteArray> session;

  public:
    Library(QString root, EvidenceStore store) : root(root), evidence(std::move(store)) {}
    SavedPackage retain(Release release, QString file, QByteArray sums, QString digest);
    SavedPackage find(const Release &release) const;
    QList<SavedPackage> verified() const;
    bool trusts(QString name, QString hash, const QJsonObject &files) const;
};
SavedPackage readPackage(QString directory);
void writePackage(const SavedPackage &, QString directory);
} // namespace sa
