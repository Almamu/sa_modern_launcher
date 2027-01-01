#pragma once
#include "core/events.hpp"
#include <QDialog>
#include <functional>
class QLabel;
class QProgressBar;
class QPushButton;
namespace sa {
enum class Style { Windows, Gnome, Mac };
Style host();
class Window : public QDialog {
    QWidget *symbol;
    QLabel *title, *body, *note;
    QProgressBar *progress;
    QPushButton *retry, *play, *quit, *settings, *importButton;
    Snapshot last;

  public:
    std::function<void(Command)> send;
    Window(Style style = host());
    void render(const Snapshot &);
    void reject() override;
};
} // namespace sa
