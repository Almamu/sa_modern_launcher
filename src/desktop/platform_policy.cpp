#include "window.hpp"
namespace sa {
Style host() {
#ifdef Q_OS_WIN
    return Style::Windows;
#elif defined(Q_OS_MACOS)
    return Style::Mac;
#else
    return Style::Gnome;
#endif
}
} // namespace sa
