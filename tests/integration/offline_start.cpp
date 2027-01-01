#include "../support/host_fixture.hpp"
#include "../support/package_fixture.hpp"
#include "adapters/transfer.hpp"
#include "runtime/workflow.hpp"
#include <QNetworkProxy>
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    QNetworkProxy::setApplicationProxy(QNetworkProxy(QNetworkProxy::HttpProxy, "127.0.0.1", 1));
    fixture::Installation f(fixture::State::Manual);
    fixture::Host host;
    EvidenceStore trust{[&](QString k) { return host.read(k); },
                        [&](QString k, QByteArray v) { return host.save(k, v); }};
    auto paths = resolveStorage(Distribution::Portable, f.root, {}, {}, {});
    auto pc = readJson(":/catalog/pc/1.0-us.json");
    CHECK(!pc.isEmpty());
    for (const auto &item : pc) {
        auto record = item.toObject();
        if (record["required"].toBool())
            fixture::write(f.source + "/" + record["destination"].toString(), "mod");
    }
    QFile child(app.arguments().at(1));
    CHECK(child.open(QFile::ReadOnly));
    auto bytes = child.readAll();
    auto work = workflow(f.source, paths, trust);
    Snapshot last;
    auto capture = [&](Snapshot s) { last = s; };
    work({Command::Start, 1}, capture, false);
    CHECK(last.phase == Phase::Ready && last.home->offline && !last.home->playable());
    Library library(paths.archives, trust);
    for (auto tag : {"v8.9.0", "v8.10.0"}) {
        fixture::Package p(f.root + "/download", tag, platform(), fixture::Fault::None, bytes);
        Release r{tag, p.name.toStdString(), "sha256:" + p.digest.toStdString()};
        r.platform = platform().toStdString();
        library.retain(r, p.path, p.sums, p.digest);
    }
    const auto foreign =
        platform().startsWith("linux-") ? QString("windows-x64") : QString("linux-x86-64");
    fixture::Package other(f.root + "/download", "v9.0.0", foreign);
    Release foreignRelease{"v9.0.0", other.name.toStdString(),
                           "sha256:" + other.digest.toStdString()};
    foreignRelease.platform = foreign.toStdString();
    library.retain(foreignRelease, other.path, other.sums, other.digest);
    auto approve = [&](Work &execute, bool allow) {
        auto claim = [allow] { return allow; };
        execute({Command::PlayOffline, 30, claim, {}, last.home}, capture, false);
        CHECK(last.phase == Phase::ConfirmAssets);
        execute({Command::Continue, 31, claim, {}, last.home}, capture, false);
    };
    work({Command::Refresh, 2}, capture, false);
    CHECK(last.phase == Phase::Ready && last.home->offline);
    CHECK(last.target == "v8.10.0" && last.local.empty());
    CHECK(!QFileInfo::exists(paths.runtime + "/" + executable()));
    approve(work, false);
    CHECK(last.local == "v8.10.0");
    CHECK(!QFileInfo::exists(f.source + "/handoff.txt"));
    CHECK(QFile::remove(paths.runtime + "/" + executable()));
    work({Command::Refresh, 3}, capture, false);
    CHECK(last.phase == Phase::Ready && last.home->offline && last.home->playable());
    CHECK(!QFileInfo::exists(paths.runtime + "/" + executable()));
    CHECK(!QFileInfo::exists(f.source + "/handoff.txt"));
    approve(work, true);
    CHECK(last.phase == Phase::Done);
    CHECK(QFileInfo::exists(paths.runtime + "/" + executable()));
    QFile result(f.source + "/handoff.txt");
    for (int i = 0; i < 200 && !result.size(); ++i)
        QThread::msleep(10);
    CHECK(result.open(QFile::ReadOnly));
    auto record = result.readAll();
    CHECK(record.count('\n') == 1);
    CHECK(record.contains(f.source.toUtf8()));
    CHECK(record.contains(paths.runtime.toUtf8()));
    CHECK(hashFile(f.source + "/data/gta.dat") != hashFile(paths.runtime + "/data/gta.dat"));
    auto retained = library.verified();
    CHECK(retained.size() == 3);
    auto installed = resolveStorage(Distribution::Installed, f.root, f.root + "/config",
                                    f.root + "/user", f.root + "/cache");
    Preferences prefs;
    prefs.source = f.source.toStdString();
    migrate(paths, installed, prefs, retained, false);
    CHECK(Library(installed.archives, trust).verified().size() == 3);
    CHECK(!QFileInfo::exists(installed.runtime + "/models/gta3.img"));
    CHECK(hashFile(installed.runtime + "/" + executable()) ==
          hashFile(paths.runtime + "/" + executable()));

    const auto payload = qEnvironmentVariable("SA_TEST_PAYLOAD");
    if (payload.isEmpty())
        return 0;
    QTemporaryDir output;
    const auto dest = QFileInfo(output.path()).canonicalFilePath();
    exportPortable(installed, dest, payload, Library(installed.archives, trust).verified(), false);
    auto exported = resolveStorage(Distribution::Portable, dest, {}, {}, {});
    CHECK(!QFileInfo::exists(exported.preferences + "/preferences.json"));
    CHECK(!QFileInfo::exists(exported.runtime + "/models/gta3.img"));
    QProcess probe;
    auto env = QProcessEnvironment::systemEnvironment();
    for (auto key : {"QT_PLUGIN_PATH", "QT_QPA_PLATFORM_PLUGIN_PATH", "LD_LIBRARY_PATH",
                     "DYLD_LIBRARY_PATH", "DYLD_FRAMEWORK_PATH"})
        env.remove(key);
#ifdef Q_OS_WIN
    env.insert("PATH", env.value("SystemRoot") + "/System32");
    const auto launcher = dest + "/sa_modern_launcher.exe";
#elif defined(Q_OS_MACOS)
    const auto launcher = dest + "/sa_modern_launcher.app/Contents/MacOS/sa_modern_launcher";
#else
    env.insert("QT_QPA_PLATFORM", "offscreen");
    const auto launcher = dest + "/sa_modern_launcher";
#endif
    probe.setProcessEnvironment(env);
    probe.start(launcher, {"--check-distribution", "portable"});
    CHECK(probe.waitForFinished(15000));
    if (probe.exitCode() != 0)
        qWarning() << probe.readAllStandardError();
    CHECK(probe.exitStatus() == QProcess::NormalExit && probe.exitCode() == 0);
    host.device = "two";
    Library fresh(exported.archives, trust);
    CHECK(fresh.verified().isEmpty());
    CHECK(QDir().rename(installed.archives, installed.archives + ".unavailable"));
    CHECK(QDir().rename(installed.runtime, installed.runtime + ".unavailable"));
    for (const auto &p : retained) {
        auto incoming = readPackage(exported.archives + "/" + p.digest + "-" + q(p.release.asset));
        importArchive(fresh, incoming, p.digest);
    }
    CHECK(fresh.verified().size() == 3);
    result.close();
    CHECK(result.remove());
    auto second = workflow(f.source, exported, trust);
    second({Command::Start, 5}, capture, false);
    CHECK(last.phase == Phase::Ready && last.home->offline);
    CHECK(!QFileInfo::exists(result.fileName()));
    approve(second, true);
    CHECK(last.phase == Phase::Done);
    for (int i = 0; i < 200 && !result.size(); ++i)
        QThread::msleep(10);
    CHECK(result.open(QFile::ReadOnly));
    CHECK(result.readAll().contains(exported.runtime.toUtf8()));
    return 0;
}
