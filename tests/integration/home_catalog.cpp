#include "../support/home_catalog.hpp"
#include "../support/session_fixture.hpp"
#include "adapters/network.hpp"
#include "adapters/notes.hpp"

using namespace sa;
using fixture::HomeCatalog;

template <class F> void rejected(F operation) {
    try {
        operation();
    } catch (const Failure &) {
        return;
    }
    CHECK(false);
}

// Simulate a notes refresh racing selection changes, including A -> B -> A.
// Deliver replies on a virtual clock so the regression never depends on scheduler timing.
static void delayedNotes(const std::vector<Candidate> &rows, const HomeCatalog &api) {
    Session session;
    std::vector<std::pair<std::chrono::milliseconds, Snapshot>> arrivals;
    for (int i = 0; i < 20; ++i) {
        CHECK(session.command(i == 0    ? Command::Start
                              : i == 10 ? Command::Refresh
                                        : Command::Select));
        auto selection = std::make_shared<Home>();
        selection->inventory = std::make_shared<HomeInventory>();
        selection->selection = i + 1;
        selection->context = selection->catalog = i < 10 ? 1 : 2;
        auto candidate = rows[(i + 1) % 2];
        if (i >= 10)
            candidate.release.platform = "windows-x64";
        selection->target = candidate;
        selection->target.notes.reset();
        Snapshot state = session.state();
        state.phase = Phase::Ready;
        state.home = selection;
        state.sequence = 1;
        CHECK(session.accept(state));
        auto completed = std::make_shared<Home>(*selection);
        completed->target.notes = candidate.notes;
        state.home = completed;
        state.sequence = 2;
        arrivals.emplace_back(api.responses.value(api.notes(candidate.release.id)).delay +
                                  std::chrono::milliseconds(i),
                              state);
    }
    std::stable_sort(arrivals.begin(), arrivals.end(),
                     [](const auto &a, const auto &b) { return a.first < b.first; });
    for (const auto &[time, response] : arrivals)
        CHECK(session.accept(response) == (response.home->selection == 20));
    CHECK(session.state().home->target.notes == rows[0].notes);
    CHECK(session.state().home->target.release.platform == "windows-x64");
}

int main() {
    HomeCatalog api;
    QStringList calls;
    std::atomic_bool stop{};
    auto get = [&](QString url, const std::atomic_bool &cancel, QDeadlineTimer deadline) {
        CHECK(!cancel && deadline.remainingTime() > 0 && deadline.remainingTime() < 30000);
        calls.append(url);
        CHECK(api.responses.contains(url));
        auto reply = api.responses.value(url);
        if (reply.status != 200)
            throw Failure{Phase::Interrupted};
        return MetadataResponse{reply.body, reply.link};
    };
    const QString build = "linux-x86-64";
    auto list = [&] { return listReleases({build}, stop, get); };
    auto rows = list();
    CHECK(calls == QStringList({api.page(1), api.page(2)}));
    CHECK(rows.size() == 3 && rows.front().release.tag == "v1.10.0");
    delayedNotes(rows, api);
    CHECK(rows[1].release.tag == "v1.9.0" && rows.back().release.tag == "v1.2.0");
    const auto &latest = rows.front().release;
    CHECK(rows.front().remote && latest.id == 110 && latest.assetId == 1101 &&
          latest.checksumsId == 1102);
    CHECK(rows.back().notes->status == NotesStatus::Empty);
    CHECK(rows.front().notes->body.find("<script>") != std::string::npos);
    CHECK(releaseNotes(latest, stop, get).body == rows.front().notes->body);
    CHECK(calls.size() == 3 && calls.back() == api.notes(110)); // No embedded media or asset fetch.
    auto endpoint = api.releases() + "/tags/v1.10.0";
    api.responses[endpoint] = api.responses.value(api.notes(110));
    CHECK(exactRelease("v1.10.0", build, stop, get).release.assetId == latest.assetId);
    api.responses[endpoint] = api.responses.value(api.notes(109));
    rejected([&] { exactRelease("v1.10.0", build, stop, get); });
    api.responses[api.notes(110)] = api.responses.value(api.notes(109));
    rejected([&] { releaseNotes(latest, stop, get); });
    api.responses[api.notes(110)].status = 503;
    rejected([&] { releaseNotes(latest, stop, get); });

    auto &first = api.responses[api.page(1)];
    first.link = "<https://api.github.com/repositories/1446353908/releases?page=2&per_page=30>;"
                 " rel=\"next\", <https://api.github.com/repositories/1446353908/releases?"
                 "page=2&per_page=30>; rel=\"last\"";
    CHECK(list().size() == 3);
    for (auto link :
         {api.next(1), api.next(2).replace("Almamu", "Other"), api.next(2) + "," + api.next(2),
          api.next(2).replace("github.com", "example.invalid"), api.next(2).replace("30", "99"),
          QByteArray("bad link")}) {
        first.link = link;
        rejected(list);
    }
    first.link = api.next(2);
    for (int status : {403, 429, 503}) {
        api.failPage(2, status);
        rejected(list);
    }
    for (auto body :
         {QByteArray("{}"), QByteArray("[null]"), QByteArray(2 * 1024 * 1024 + 1, ' ')}) {
        api.responses[api.page(2)] = {body};
        rejected(list);
    }
    stop = true;
    rejected(list);
    stop = false;
    api.setPage(1, {});
    CHECK(list().empty());
    auto apple = api.release(901, "v9.0.1", "macos-arm64");
    api.setPage(1, {apple});
    const QStringList appleBuilds{"macos-universal", "macos-arm64"};
    CHECK(listReleases(appleBuilds, stop, get).at(0).release.platform == "macos-arm64");
    auto assets = apple["assets"].toArray();
    auto universal = api.asset(9013, "gtasa-pc-v9.0.1-macos-universal.zip");
    assets.append(universal);
    apple["assets"] = assets;
    api.setPage(1, {apple});
    auto mac = listReleases(appleBuilds, stop, get);
    CHECK(mac.size() == 1 && mac.front().release.platform == "macos-universal");
    CHECK(listReleases({"macos-arm64"}, stop, get).size() == 1);
    assets.append(universal);
    apple["assets"] = assets;
    api.setPage(1, {apple});
    CHECK(listReleases(appleBuilds, stop, get).empty());
    for (int n = 1; n <= 100; ++n)
        api.setPage(n, {}, api.next(n + 1));
    rejected(list);
    auto large = QByteArray("[]").leftJustified(2 * 1024 * 1024);
    for (int n = 1; n <= 17; ++n)
        api.responses[api.page(n)] = {large, n == 17 ? QByteArray{} : api.next(n + 1)};
    rejected(list);

    QTemporaryDir tmp;
    CHECK(tmp.isValid());
    NotesCache cache(QFileInfo(tmp.path()).canonicalFilePath());
    CHECK(!cache.read(latest));
    cache.write(latest, *rows.front().notes);
    QElapsedTimer timer;
    timer.start();
    auto cached = cache.read(latest);
    CHECK(cached && cached->status == NotesStatus::Cached && timer.elapsed() < 1000);
    rejected([&] { releaseNotes(latest, stop, get); });
    CHECK(cache.read(latest)->body == cached->body);
    auto different = latest;
    different.id++;
    CHECK(!cache.read(different));
    different = latest;
    different.tag = "v1.11.0";
    CHECK(!cache.read(different));
    different = latest;
    different.digest = "sha256:" + std::string(64, 'b');
    CHECK(!cache.read(different));
    Notes empty{"", cached->published, "2027-01-01T10:00:00Z", NotesStatus::Empty};
    cache.write(latest, empty);
    cache.write(latest, *rows.front().notes); // Late old response must not restore removed notes.
    CHECK(cache.read(latest)->body.empty() && cache.read(latest)->updated == empty.updated);
    Notes noTime{"one", "", "", NotesStatus::Published};
    cache.write(different, noTime);
    noTime.body = "two";
    cache.write(different, noTime);
    CHECK(cache.read(different)->body == "two" && cache.read(latest)->body.empty());
    QFile unrelated(tmp.filePath("unrelated.json"));
    CHECK(unrelated.open(QIODevice::WriteOnly));
    unrelated.close();
    for (unsigned n = 1; n <= 18; ++n) {
        different.id = n;
        cache.write(different,
                    Notes{std::string(1024 * 1024, 'x'), "", "", NotesStatus::Published});
        CHECK(cache.read(different));
    }
    CHECK(unrelated.exists());
    different.id = 1;
    CHECK(!cache.read(different));
    qint64 total = 0;
    for (const auto &entry : QDir(tmp.filePath("release-notes")).entryInfoList(QDir::Files))
        total += entry.size();
    CHECK(total > 0 && total <= 16 * 1024 * 1024);
    different.id = 18;
    for (const auto &entry : QDir(tmp.filePath("release-notes")).entryInfoList(QDir::Files)) {
        QFile broken(entry.filePath());
        CHECK(broken.open(QIODevice::WriteOnly | QIODevice::Truncate));
        CHECK(broken.write("invalid") == 7);
    }
    CHECK(!cache.read(different));
}
