#include "adapters/notes.hpp"
#include "../support/home_flow.hpp"
#include "desktop/window.hpp"
#include "runtime/runner.hpp"
#include <QtWidgets>
using namespace sa;

// Drive the actual runner and widgets in a fresh process, with only synthetic
// account evidence and no access to the network.
static int probe(const QString &dir) {
    auto paths = resolveStorage(Distribution::Portable, dir + "/Launcher", {}, {}, {});
    auto records = readJson(dir + "/proof.json");
    EvidenceStore trust{
        [&](QString key) { return QByteArray::fromHex(records.value(key).toString().toLatin1()); },
        [](QString, QByteArray) { return false; }};
    Services services;
    services.get = [](QString, const std::atomic_bool &, QDeadlineTimer) -> MetadataResponse {
        throw Failure{Phase::Timeout};
    };
    Window window;
    Snapshot last;
    Runner runner(workflow(dir + "/Player files", paths, trust, {}, services), [&](Snapshot s) {
        last = s;
        window.render(s);
    });
    auto wait = [&](auto condition) {
        QElapsedTimer limit;
        limit.start();
        while (!condition() && limit.elapsed() < 15000) {
            QCoreApplication::processEvents(QEventLoop::AllEvents, 10);
            QThread::msleep(1);
        }
        if (!condition())
            fprintf(stderr, "probe phase=%d detail=%s target=%s source=%s rows=%zu\n",
                    int(last.phase), last.detail.c_str(), last.target.c_str(), last.source.c_str(),
                    last.home ? last.home->rows.size() : 0);
        CHECK(condition());
    };
    Snapshot initial;
    initial.phase = Phase::Checking;
    initial.home = std::make_shared<Home>();
    window.render(initial);
    window.show();
    bool responsive = false;
    window.send = [&](Command c) {
        if (c == Command::Settings)
            responsive = true;
    };
    window.choose = [&](Choice choice) { CHECK(runner.send(Command::Select, choice)); };
    CHECK(runner.send(Command::Start));
    QTimer::singleShot(0, &window,
                       [&] { window.findChild<QPushButton *>("homeSettings")->click(); });
    wait([&] { return responsive; });
    puts("responsive");
    fflush(stdout);
    wait([&] { return last.phase == Phase::Ready; });
    CHECK(last.home->rows.size() == 100);
    qint64 maximum = 0;
    for (int i = 0; i < 20; ++i) {
        auto tag = "v2.0." + std::to_string(i % 2 + 1);
        QElapsedTimer timer;
        timer.start();
        window.choose({tag});
        wait([&] { return last.phase == Phase::Ready && last.target == tag; });
        CHECK(last.home->target.notes && last.home->target.notes->status == NotesStatus::Cached);
        CHECK(window.findChild<QTextEdit *>("homeNotes")->toPlainText().contains(q(tag)));
        maximum = (std::max)(maximum, timer.elapsed());
    }
    fprintf(stderr, "20 UI selections with cached notes max=%lldms\n", (long long)maximum);
    CHECK(maximum <= 200);
    runner.send(Command::Close);
    return 0;
}
int main(int argc, char **argv) {
    QApplication app(argc, argv);
    if (app.arguments().value(1) == "--probe")
        return probe(app.arguments().at(2));
    fixture::Flow f(app.arguments().at(1));
    auto p = f.makePackage("v1.3.0", 13);
    f.available = {p};
    for (auto c : {Command::Start, Command::CancelSettings, Command::Refresh}) {
        f.send(c);
        CHECK(f.last.phase == Phase::Ready && f.last.home->playable());
        CHECK(f.last.target == "v1.3.0" && f.last.local.empty());
        CHECK(!f.bytes && !f.starts() && !f.claims);
        CHECK(!QFileInfo::exists(f.paths.runtime));
    }
    f.change = true;
    f.play();
    CHECK(f.last.phase == Phase::Changed && !f.bytes && !f.claims);
    f.change = false;
    f.send(Command::Refresh);
    f.play();
    CHECK(f.last.phase == Phase::Done);
    f.waitForStarts(1);
    CHECK(f.claims == 1 && f.bytes == p.release.size && f.handoffs().contains(f.source.toUtf8()));
    f.send(Command::Play);
    CHECK(f.claims == 1);
    f.reopen();
    f.send(Command::Start);
    CHECK(f.last.home->target.installed);
    f.available = {f.makePackage("v1.2.0", 12)};
    f.send(Command::Refresh);
    CHECK(f.last.target == "v1.3.0" && f.last.home->published == "v1.2.0");
    f.play();
    f.waitForStarts(2);
    CHECK(f.claims == 2 && f.bytes == p.release.size && f.last.local == "v1.3.0");
    qInfo() << "archive bytes" << f.bytes << "repeat bytes 0, children" << f.starts();
    // No claim during a metadata retry, cancelled download or rollback.
    for (auto at : {Phase::Download, Phase::Installing, Phase::Verifying, Phase::Starting}) {
        fixture::Flow x(app.arguments().at(1));
        x.available = {x.makePackage("v1.0.0", 10)};
        x.send(Command::Start);
        x.send(Command::Play);
        CHECK(x.last.phase == Phase::ConfirmAssets);
        std::atomic_bool stop = false;
        bool installing = false;
        x.onEvent = [&](Snapshot s) {
            if (s.phase == Phase::Installing)
                installing = true;
            if (s.phase == at && (at != Phase::Verifying || installing))
                stop = true;
        };
        x.send(Command::Continue, {}, stop);
        CHECK(stop && !x.starts() && !x.claims);
        x.onEvent = {};
        x.send(Command::Cancel);
        CHECK(x.last.phase == Phase::Cancelled && !x.last.home->retryAttempt);
        CHECK((at == Phase::Starting) == (x.last.local == "v1.0.0"));
        CHECK(!Store(x.paths.runtime).pending());
        x.send(Command::RetryAttempt);
        CHECK(!x.claims);
    }
    fixture::Flow x(app.arguments().at(1));
    x.available = {x.makePackage("v1.0.0", 10)};
    x.space = 0;
    x.send(Command::Start);
    x.play();
    CHECK(x.last.phase == Phase::Space && !x.last.detail.empty() && !x.bytes && !x.claims);
    x.change = true;
    x.send(Command::RetryAttempt);
    CHECK(x.last.phase == Phase::Changed && !x.claims);
    x.space = 1LL << 40;
    x.change = false;
    x.failStart = true;
    x.send(Command::Refresh);
    x.play();
    CHECK(x.last.phase == Phase::LaunchFailed && x.last.local == "v1.0.0" && x.claims == 1 &&
          !x.starts());
    auto transferred = x.bytes;
    x.failStart = false;
    x.send(Command::RetryAttempt);
    x.waitForStarts(1);
    CHECK(x.last.phase == Phase::Done && x.bytes == transferred && x.claims == 2);
    x.reopen();
    x.send(Command::Start);
    CHECK(QDir().rename(x.source, x.source + ".old"));
    x.play();
    CHECK(x.last.phase == Phase::Invalid && x.claims == 2);
    fprintf(stderr, "first=%llu repeat=0 children=%d shortfall=blocked retry=one cancelled=4\n",
            (unsigned long long)f.bytes, f.starts());

    fixture::Flow many(app.arguments().at(1));
    many.offline = true;
    NotesCache cache(many.paths.cache);
    quint64 size = 0;
    for (int i = 1; i <= 100; ++i) {
        auto tag = QString("v2.0.%1").arg(i);
        auto saved = many.retain(many.makePackage(tag, 1000 + i));
        size += saved.release.size;
        cache.write(saved.release, Notes{tag.toStdString(), {}, {}, NotesStatus::Published});
    }
    QElapsedTimer clock;
    clock.start();
    qint64 first = -1, maximum = 0;
    many.onEvent = [&](Snapshot s) {
        if (first < 0)
            first = clock.elapsed();
        if (s.home->pending)
            CHECK(!s.home->playable());
    };
    many.send(Command::Start);
    CHECK(first >= 0 && first < 2000 && many.last.home->rows.size() == 100);
    CHECK(many.last.target == "v2.0.100");
    for (int i = 0; i < 20; ++i) {
        auto tag = "v2.0." + std::to_string(i % 2 + 1);
        clock.restart();
        many.send(Command::Select, {tag});
        maximum = (std::max)(maximum, clock.elapsed());
        auto &target = many.last.home->target;
        CHECK(target.notes && target.notes->status == NotesStatus::Cached &&
              target.notes->body == tag);
        CHECK(target.release.tag == tag && many.last.home->playable());
    }
    CHECK(maximum <= 200 && !many.starts());
    many.play();
    QJsonObject proofs;
    for (auto it = many.records.cbegin(); it != many.records.cend(); ++it)
        proofs[it.key().mid(many.key("").size())] = QString::fromLatin1(it.value().toHex());
    saveJson(many.path("proof.json"), proofs);
    for (auto mode : {"first", "repeat"}) {
        QProcess child;
        child.setProcessChannelMode(QProcess::ForwardedErrorChannel);
        clock.restart();
        child.start(app.applicationFilePath(),
                    {"--probe", QFileInfo(many.home.filePath(many.account)).canonicalFilePath()});
        CHECK(child.waitForReadyRead(5000));
        auto elapsed = clock.elapsed();
        CHECK(child.readLine().trimmed() == "responsive");
        fprintf(stderr, "%s process to Settings=%lldms\n", mode, (long long)elapsed);
        CHECK(elapsed <= 2000 && child.waitForFinished(30000));
        CHECK(child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0);
    }
    many.waitForStarts(1);
    CHECK(many.bytes == 0);
    fprintf(stderr,
            "100 archives bytes=%llu first-event=%lldms 20 selections incl cached notes max=%lldms "
            "game transfer=0\n",
            (unsigned long long)size, (long long)first, (long long)maximum);
}
