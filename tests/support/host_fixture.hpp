#pragma once
#include "package_fixture.hpp"
#include "adapters/library.hpp"
#include "adapters/platform/storage.hpp"
#include <QtCore>

namespace fixture {
struct Host {
    QTemporaryDir home;
    QString account = "alice", device = "one";
    bool locked = false;
    QHash<QString, QByteArray> records;
    std::chrono::milliseconds now{};
    int failAt = -1, publications = 0;
    QString path(QString kind) const {
        const auto root = QFileInfo(home.path()).canonicalFilePath();
        CHECK(home.isValid() && !root.isEmpty());
        return root + "/" + account + "/" + kind;
    }
    QString key(QString id) const { return device + "/" + account + "/" + id; }
    QByteArray read(QString id) const { return locked ? QByteArray{} : records.value(key(id)); }
    bool save(QString id, QByteArray value) {
        if (locked)
            return false;
        records.insert(key(id), value);
        return true;
    }
    void advance(std::chrono::milliseconds delta) {
        CHECK(delta.count() >= 0);
        now += delta;
    }
    void beforePublish() {
        if (++publications == failAt)
            throw sa::Failure{sa::Phase::InstallFailed};
    }
};

// Nothing is installed or trusted until a test explicitly retains a package.
struct HomeHost : Host {
    QString source;
    sa::StoragePaths paths;
    sa::Library library;
    QByteArray child;

    sa::EvidenceStore trust() {
        return {[this](QString id) { return read(id); },
                [this](QString id, QByteArray proof) { return save(id, proof); }};
    }

    explicit HomeHost(QString childPath, sa::Distribution mode = sa::Distribution::Portable)
        : source(path("Player files")),
          paths(sa::resolveStorage(mode, path("Launcher"), path("Config"), path("Data"),
                                   path("Cache"))),
          library(paths.archives, trust()) {
        CHECK(home.isValid());
        QFile program(childPath);
        CHECK(program.open(QIODevice::ReadOnly));
        child = program.readAll();
        CHECK(!child.isEmpty());
        CHECK(QDir().mkpath(paths.home));
        auto catalog = sa::readJson(":/catalog/pc/1.0-us.json");
        CHECK(!catalog.isEmpty());
        for (const auto &entry : catalog) {
            auto file = entry.toObject();
            if (file["required"].toBool())
                write(source + "/" + file["destination"].toString(), "player");
        }
        write(source + "/models/custom.txd", "mod");
        write(source + "/GTASAsf1.b", "save");
        write(source + "/sa.ini", "settings");
    }

    sa::SavedPackage makePackage(QString tag, quint64 id, QString build = sa::platform(),
                                 QByteArray revision = {}) const {
        Package pkg(path("Incoming/") + QUuid::createUuid().toString(QUuid::WithoutBraces),
                    tag, build, Fault::None, child, tag.toUtf8() + revision);
        sa::Release release{tag.toStdString(), pkg.name.toStdString(),
                            "sha256:" + pkg.digest.toStdString(), id, id * 10 + 1,
                            quint64(QFileInfo(pkg.path).size()), id * 10 + 2, build.toStdString()};
        return {release, pkg.path, pkg.digest, pkg.sums, {}};
    }

    sa::SavedPackage retain(const sa::SavedPackage &p) {
        return library.retain(p.release, p.path, p.sums, p.digest);
    }
    QList<sa::SavedPackage> retainPair() {
        return {retain(makePackage("v1.2.0", 12)), retain(makePackage("v1.3.0", 13))};
    }

    // A different release with matching SHA256SUMS but no independent device proof.
    sa::SavedPackage untrustedCopy() const {
        auto p = makePackage("v1.4.0", 14);
        auto folder = paths.archives + "/" + p.digest + "-" + sa::q(p.release.asset);
        CHECK(QDir().mkpath(folder));
        sa::writePackage(p, folder);
        return sa::readPackage(folder);
    }
    sa::SavedPackage alteredCopy(const sa::SavedPackage &p) const {
        auto copy = p;
        copy.path = path("Altered/") + sa::q(p.release.asset);
        CHECK(QDir().mkpath(QFileInfo(copy.path).absolutePath()));
        CHECK(QFile::copy(p.path, copy.path));
        CHECK(QFile::resize(copy.path, 8));
        return copy;
    }

    QMap<QString, QString> playerHashes() const {
        QMap<QString, QString> result;
        QDirIterator entries(source, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
        while (entries.hasNext()) {
            auto file = entries.next();
            const auto relative = QDir(source).relativeFilePath(file);
            if (relative != "handoff.txt")
                result.insert(relative, sa::hashFile(file));
        }
        return result;
    }
    QByteArray handoffs() const {
        QFile log(source + "/handoff.txt");
        return log.open(QIODevice::ReadOnly) ? log.readAll() : QByteArray{};
    }
    int starts() const { return handoffs().count('\n'); }
    void waitForStarts(int expected) const {
        QElapsedTimer timer;
        timer.start();
        while (starts() < expected && timer.elapsed() < 5000)
            QThread::msleep(10);
        CHECK(starts() == expected);
    }
};
} // namespace fixture
