#pragma once
#include "core/events.hpp"
#include <QString>
namespace sa {
struct View {
    QString title, body;
};
View present(const Snapshot &);
} // namespace sa
