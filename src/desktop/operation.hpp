#pragma once
#include <QWidget>
#include <atomic>
#include <functional>
class QMessageBox;
class QProgressDialog;
namespace sa {
enum class Notice {
    Generic,
    MissingSource,
    MigrationFailed,
    ConfirmShare,
    Result,
    Rejected,
    Verified,
    ExportFailed
};
bool perform(QWidget *, QString, std::function<void(const std::atomic_bool &)>,
             Notice failure = Notice::Generic, std::function<QString()> status = {});
QString migrationStatus(QString destination, int completed, int total);

void configureTransfer(QMessageBox &, bool switching, QString source, QString destination,
                       int packages, quint64 size);
void configureProgress(QProgressDialog &, QString label);

void configureNotice(QMessageBox &, Notice, QString detail = {});
} // namespace sa
