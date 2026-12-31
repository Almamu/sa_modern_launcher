#pragma once
#include <QString>
#include <cstdint>
namespace sa {
class Lock {
    intptr_t handle = -1;

  public:
    explicit Lock(const QString &root);
    ~Lock();
    Lock(const Lock &) = delete;
    Lock &operator=(const Lock &) = delete;
};
} // namespace sa
