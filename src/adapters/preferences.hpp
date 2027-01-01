#pragma once
#include "platform/storage.hpp"
#include <QStringList>
namespace sa {
QStringList candidates(QString home, QString saved = {});
QStringList compatibleBuilds();
Preferences loadPreferences(const StoragePaths &);
void savePreferences(const StoragePaths &, const Preferences &);
bool switched(const StoragePaths &);
StoragePaths installedStorage();
StoragePaths configuredPaths(StoragePaths, const Preferences &);
} // namespace sa
