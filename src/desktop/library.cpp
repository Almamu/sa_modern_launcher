#include "operation.hpp"
#include "library.hpp"
#include <QtWidgets>
namespace sa {
VerifyDialog::VerifyDialog(QString tag, QString platform, QString filename, QWidget *parent)
    : QDialog(parent) {
    setWindowTitle(tr("Verify the release"));
    auto form = new QFormLayout(this);
    auto help = new QLabel(
        tr("On a trusted device, find this stable release on GitHub (Almamu/sa_modern). Check the "
           "platform and filename, then paste the official SHA-256 for that file."));
    help->setWordWrap(true);
    form->addRow(help);
    auto label = [](QString text) {
        auto field = new QLabel(text);
        field->setTextFormat(Qt::PlainText);
        field->setWordWrap(false);
        field->setMinimumWidth(field->sizeHint().width());
        field->setTextInteractionFlags(Qt::TextSelectableByMouse);
        return field;
    };
    form->addRow(tr("Release"), label(tag + " · " + platform));
    form->addRow(tr("File"), label(filename));
    value = new QLineEdit;
    value->setPlaceholderText(tr("Paste 64 hex characters"));
    value->setValidator(
        new QRegularExpressionValidator(QRegularExpression("[0-9a-fA-F]{64}"), value));
    form->addRow(tr("SHA-256"), value);
    auto box = new QDialogButtonBox(QDialogButtonBox::Cancel);
    auto verify = box->addButton(tr("Verify"), QDialogButtonBox::AcceptRole);
    auto online = box->addButton(tr("Check online"), QDialogButtonBox::ActionRole);
    verify->setDefault(true);
    verify->setEnabled(false);
    connect(value, &QLineEdit::textChanged, this,
            [this, verify] { verify->setEnabled(value->hasAcceptableInput()); });
    connect(online, &QPushButton::clicked, this, [this] { done(Online); });
    connect(box, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(box, &QDialogButtonBox::rejected, this, &QDialog::reject);
    form->addRow(box);
    resize(520, sizeHint().height());
}
QString VerifyDialog::digest() const { return value->text().toLower(); }
ArchiveDialog::ArchiveDialog(QStringList packages, QWidget *parent) : QDialog(parent) {
    setWindowTitle(tr("Saved releases"));
    auto layout = new QVBoxLayout(this);
    layout->addWidget(new QLabel(
        tr("Every verified download stays here until you remove it. Select packages to share.")));
    auto list = new QListWidget;
    for (auto name : packages) {
        auto item = new QListWidgetItem(name, list);
        item->setCheckState(Qt::Unchecked);
    }
    layout->addWidget(list);
    auto box = new QDialogButtonBox;
    auto share = box->addButton(tr("Export…"), QDialogButtonBox::ActionRole);
    auto get = box->addButton(tr("Import…"), QDialogButtonBox::ActionRole);
    auto close = box->addButton(tr("Done"), QDialogButtonBox::AcceptRole);
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(get, &QPushButton::clicked, this, [this] {
        auto dir = QFileDialog::getExistingDirectory(this, tr("Import saved releases"));
        if (!dir.isEmpty() && importFrom) {
            importFrom(dir);
            accept();
        }
    });
    connect(share, &QPushButton::clicked, this, [this, list] {
        QList<int> rows;
        for (int i = 0; i < list->count(); ++i)
            if (list->item(i)->checkState() == Qt::Checked)
                rows << i;
        if (rows.isEmpty())
            return;
        auto dir = QFileDialog::getExistingDirectory(this, tr("Export saved releases"));
        if (dir.isEmpty() || !exportTo)
            return;
        QMessageBox confirm(this);
        configureNotice(confirm, Notice::ConfirmShare, QString::number(rows.size()));
        if (confirm.exec() == QMessageBox::Ok)
            exportTo(rows, dir);
    });
    layout->addWidget(box);
}
} // namespace sa
