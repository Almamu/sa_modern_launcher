#include "../support/home_flow.hpp"
using namespace sa;
int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    fixture::Flow f(app.arguments().at(1));
    auto pair = f.retainPair();
    auto hashes = f.playerHashes();
    f.available = pair;
    f.send(Command::Start);
    CHECK(f.last.home->rows.size() == 2);
    int expected = 0;
    for (auto pin : {"", "v1.2.0", ""}) {
        f.reopen();
        f.send(Command::Start);
        f.send(Command::Select, {pin});
        CHECK(loadPreferences(f.paths).gameVersion == pin);
        f.reopen();
        f.send(Command::Start);
        CHECK(f.last.home->choice.tag == pin && !f.last.home->target.download());
        auto tag = f.last.target;
        f.play();
        CHECK(f.last.phase == Phase::Done && f.last.local == tag);
        f.waitForStarts(++expected);
        CHECK(!f.bytes && f.playerHashes() == hashes);
        for (auto &p : pair)
            CHECK(hashFile(p.path) == p.digest);
    }
    auto replacement = f.makePackage("v1.3.0", 23, platform(), "revision");
    f.available = {replacement};
    f.reopen();
    f.send(Command::Start);
    CHECK(!f.last.home->playable() && f.last.home->copies.size() == 2);
    f.send(Command::Select, {"", replacement.release.digest});
    CHECK(f.last.home->target.download());
    f.corrupt = true;
    f.play();
    CHECK(f.last.phase == Phase::Integrity && f.starts() == expected);
    CHECK(hashFile(pair.back().path) == pair.back().digest);
    f.corrupt = false;
    f.send(Command::RetryAttempt);
    CHECK(f.last.phase == Phase::Done);
    f.waitForStarts(++expected);
    f.offline = true;
    for (const auto &p : {pair.back(), replacement}) {
        f.reopen();
        f.send(Command::Start);
        CHECK(!f.last.home->playable());
        f.send(Command::Select, {"v1.3.0", p.release.digest});
        f.play();
        CHECK(f.last.phase == Phase::Done);
        f.waitForStarts(++expected);
        CHECK(readJson(f.paths.runtime + "/.sa_modern_launcher/receipt.json")["archive"] ==
              p.digest);
    }
    CHECK(f.library.verified().size() == 3 && f.playerHashes() == hashes);
    qInfo() << "children" << f.starts() << "verified packages 3";
    fprintf(stderr, "verified=%lld children=%d saved=%s replacement=%s\n",
            (long long)f.library.verified().size(), f.starts(), qPrintable(pair.back().digest),
            qPrintable(replacement.digest));
    auto same = replacement;
    same.release.id = 32;
    same.release.assetId = 321;
    same.release.checksumsId = 322;
    f.available = {same};
    f.offline = false;
    f.reopen();
    auto bytes = f.bytes;
    f.send(Command::Start);
    CHECK(f.last.home->copies.size() == 2);
    f.send(Command::Select, {"v1.3.0", same.release.digest});
    f.play();
    f.waitForStarts(++expected);
    CHECK(f.bytes == bytes && f.playerHashes() == hashes);
    f.reopen();
    f.send(Command::Start);
    f.send(Command::Select, {"v1.2.0"});
    auto collision = f.paths.runtime + "/data/gta.dat";
    fixture::write(collision, "player");
    f.play();
    CHECK(f.last.phase == Phase::Protected && f.starts() == expected);
    CHECK(f.playerHashes() == hashes && f.library.verified().size() == 3);
}
