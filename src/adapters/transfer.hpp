#pragma once
#include "library.hpp"
#include "preferences.hpp"
namespace sa {
using FileSet = QMap<QString, QString>;
void publishTree(QString source, QString destination, const FileSet &, const std::atomic_bool &,
                 std::function<void(QString)> finalize = {});
void copyVerified(QString source, QString destination, QString digest, const std::atomic_bool &);
void transferManaged(const StoragePaths &, const StoragePaths &, const QList<SavedPackage> &,
                     const std::atomic_bool &, std::function<void(int)> progress = {});
void migrate(const StoragePaths &, const StoragePaths &, const Preferences &,
             const QList<SavedPackage> &, const std::atomic_bool &,
             std::function<void(int)> progress = {});
void exportPortable(const StoragePaths &, QString destination, QString payload,
                    const QList<SavedPackage> &, const std::atomic_bool &);
quint64 transferSize(const StoragePaths &, const QList<SavedPackage> &, QString payload = {});
} // namespace sa
namespace sa {
struct TransferResult {
    int added = 0, skipped = 0, rejected = 0;
};
TransferResult exportArchives(const QList<SavedPackage> &, QString destination,
                              const std::atomic_bool &);
bool importArchive(Library &, SavedPackage, QString independentDigest);
QString officialDigest(const SavedPackage &, const std::atomic_bool &);
} // namespace sa
