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
    struct SessionProofs {
        QMutex mutex;
        QHash<QString, QByteArray> entries;
    };
    std::shared_ptr<SessionProofs> session = std::make_shared<SessionProofs>();
    SavedPackage verify(QString directory, const std::atomic_bool *stop) const;

  public:
    Library(QString root, EvidenceStore store) : root(root), evidence(std::move(store)) {}
    SavedPackage retain(Release release, QString file, QByteArray sums, QString digest);
    SavedPackage find(const Release &release, const std::atomic_bool *stop = nullptr) const;
    // Display hints only. These records have not yet passed byte or device-proof checks.
    QList<Release> pending(const std::atomic_bool *stop = nullptr) const;
    QList<SavedPackage> verified(const std::atomic_bool *stop = nullptr,
                                 std::function<void(const SavedPackage &)> onVerified = {},
                                 QString priorityTag = {}) const;
    bool trusts(QString name, QString hash, const QJsonObject &files) const;
};
SavedPackage readPackage(QString directory);
void writePackage(const SavedPackage &, QString directory);
} // namespace sa
