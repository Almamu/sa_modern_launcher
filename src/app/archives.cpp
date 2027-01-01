#include "archives.hpp"
#include "desktop/library.hpp"
#include "desktop/operation.hpp"
#include <QtWidgets>
namespace sa {
static void summary(QWidget *parent, TransferResult result) {
    QMessageBox box(parent);
    configureNotice(box, Notice::Result,
                    QObject::tr("Added %1 · Skipped %2 · Rejected %3")
                        .arg(result.added)
                        .arg(result.skipped)
                        .arg(result.rejected));
    box.exec();
}
void manageArchives(QWidget *parent, const StoragePaths &paths, EvidenceStore store,
                    bool directImport) {
    Library target(paths.archives, store);
    auto importPackages = [&](QString dir) {
        QStringList items;
        if (QFileInfo::exists(dir + "/manifest.json"))
            items << dir;
        else
            for (auto child :
                 QDir(dir).entryInfoList(QDir::Dirs | QDir::NoSymLinks | QDir::NoDotAndDotDot))
                if (QFileInfo::exists(child.absoluteFilePath() + "/manifest.json"))
                    items << child.absoluteFilePath();
        TransferResult result;
        for (auto path : items) {
            SavedPackage incoming;
            if (!perform(parent, QObject::tr("Checking shared archives…"),
                         [&](const auto &) { incoming = readPackage(path); })) {
                ++result.rejected;
                continue;
            }
            auto r = incoming.release;
            VerifyDialog verify(q(r.tag), q(r.platform), q(r.asset), parent);
            auto choice = verify.exec();
            if (choice == QDialog::Rejected)
                break;
            auto digest = verify.digest();
            if (choice != VerifyDialog::Online && digest != incoming.digest) {
                QMessageBox message(parent);
                configureNotice(message, Notice::Rejected);
                message.exec();
                ++result.rejected;
                continue;
            }
            bool added = false;
            if (!perform(parent, QObject::tr("Verifying the release…"), [&](const auto &stop) {
                    if (choice == VerifyDialog::Online)
                        digest = officialDigest(incoming, stop);
                    if (stop)
                        throw Failure{Phase::Interrupted};
                    added = importArchive(target, incoming, digest);
                })) {
                ++result.rejected;
                continue;
            }
            if (choice != VerifyDialog::Online && added) {
                QMessageBox message(parent);
                configureNotice(message, Notice::Verified, q(r.asset));
                message.exec();
            }
            if (added)
                ++result.added;
            else
                ++result.skipped;
        }
        summary(parent, result);
    };
    if (directImport) {
        auto dir = QFileDialog::getExistingDirectory(parent, QObject::tr("Import saved releases"),
                                                     paths.archives);
        if (!dir.isEmpty())
            importPackages(dir);
        return;
    }
    QList<SavedPackage> packages;
    if (!perform(parent, QObject::tr("Checking saved releases…"),
                 [&](const auto &stop) { packages = target.verified(&stop); }))
        return;
    QStringList names;
    for (const auto &p : packages)
        names << q(p.release.tag) + " · " + q(p.release.platform) + QObject::tr(" · Verified");
    ArchiveDialog dialog(names, parent);
    dialog.importFrom = importPackages;
    dialog.exportTo = [&](QList<int> rows, QString dir) {
        QList<SavedPackage> selected;
        for (int i : rows)
            selected << packages.at(i);
        TransferResult result;
        if (perform(&dialog, QObject::tr("Exporting saved releases…"),
                    [&](const auto &stop) { result = exportArchives(selected, dir, stop); }))
            summary(&dialog, result);
    };
    dialog.exec();
}
} // namespace sa
