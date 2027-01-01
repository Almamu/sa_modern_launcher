#pragma once
#include <QString>
#include <cstdint>
namespace sa {
QString directoryIdentity(const QString &path);
class Lock {
    intptr_t handle = -1;

  public:
    explicit Lock(const QString &root);
    ~Lock();
    Lock(const Lock &) = delete;
    Lock &operator=(const Lock &) = delete;
};
} // namespace sa

#include <QStringList>
#include <memory>
#include <vector>
namespace sa {
class RootLocks {
    std::vector<std::unique_ptr<Lock>> locks;

  public:
    explicit RootLocks(const QStringList &paths);
};
} // namespace sa
