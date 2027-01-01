#pragma once
#include "platform/storage.hpp"
#include <QStringList>
namespace sa {
QStringList candidates(QString home, QString saved = {});
QStringList compatibleBuilds();
Preferences loadPreferences(const StoragePaths &);
void savePreferences(const StoragePaths &, const Preferences &);
void saveChoice(const StoragePaths &, const std::string &tag);
bool switched(const StoragePaths &);
StoragePaths installedStorage();
StoragePaths configuredPaths(StoragePaths, const Preferences &);
} // namespace sa
