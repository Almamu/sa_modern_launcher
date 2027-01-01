#pragma once
#include "core/storage.hpp"
#include <QString>
namespace sa {
struct StoragePaths {
    QString home, preferences, runtime, archives, cache;
    bool managedUpdates;
    StorageMode mode;
};
Distribution distribution();
StoragePaths resolveStorage(Distribution, QString home, QString config, QString data,
                            QString cache);
StoragePaths nativeStorage();
QString portablePayload(const StoragePaths &paths);
} // namespace sa
