#pragma once
#include "core/storage.hpp"
#include <QDialog>
#include <functional>
class QLineEdit;
class QComboBox;
namespace sa {
class Settings : public QDialog {
    std::string gameVersion;
    QLineEdit *source, *subdir = nullptr;
    QComboBox *build, *options;

  public:
    Settings(Preferences, StorageMode, QStringList, std::function<QString()> picker = {},
             QWidget *parent = nullptr, QString home = {});
    Preferences draft() const;
    std::function<void()> transfer, manage;
};
} // namespace sa
