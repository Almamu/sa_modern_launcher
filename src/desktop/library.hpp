#pragma once
#include <QDialog>
#include <functional>
class QLineEdit;
namespace sa {
class VerifyDialog : public QDialog {
    QLineEdit *value;

  public:
    VerifyDialog(QString tag, QString platform, QString filename, QWidget *parent = nullptr);
    QString digest() const;
    static constexpr int Online = 2;
};
class ArchiveDialog : public QDialog {
  public:
    ArchiveDialog(QStringList packages, QWidget *parent = nullptr);
    std::function<void(QString)> importFrom;
    std::function<void(QList<int>, QString)> exportTo;
};
} // namespace sa
