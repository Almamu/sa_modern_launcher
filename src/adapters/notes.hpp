#pragma once
#include "core/home.hpp"
#include <QString>
namespace sa {
class NotesCache {
    QString root;

  public:
    explicit NotesCache(QString cacheRoot);
    std::shared_ptr<const Notes> read(const Release &) const;
    void write(const Release &, const Notes &) const;
};
} // namespace sa
