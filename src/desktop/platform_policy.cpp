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
void configureHome(QDialog &window, Style style) {
    // GNOME places the controls in the client header. Other platforms own the title bar.
    auto flags = Qt::WindowFlags(Qt::Window);
    if (style == Style::Gnome)
        flags |= Qt::FramelessWindowHint;
    else
        flags |= Qt::WindowTitleHint | Qt::WindowSystemMenuHint | Qt::WindowMinMaxButtonsHint |
                 Qt::WindowCloseButtonHint;
    window.setWindowFlags(flags);
}
} // namespace sa
