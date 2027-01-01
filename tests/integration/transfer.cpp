#include "../support/session_fixture.hpp"
#include "adapters/network.hpp"
using namespace sa;
int main() {
    CHECK(!allowedUrl(QUrl("https://user@github.com/")));
    CHECK(!allowedUrl(QUrl("https://github.com:123/")));
    CHECK(!stalled(29999, 0));
    CHECK(stalled(30000, 0));
    CHECK(!stalled(90000, 85000));
    CHECK(!allowedUrl(QUrl("https://github.com.invalid/")));
    CHECK(!allowedUrl(QUrl("http://github.com/")));
    CHECK(allowedUrl(QUrl("https://release-assets.githubusercontent.com/")));
    QByteArray sig(64, 'a');
    auto line = sig + "  game.zip\n";
    CHECK(expectedDigest(line, "game.zip") == sig);
    for (auto sums : {QByteArray{}, line + line, QByteArray("xx  game.zip")}) {
        try {
            expectedDigest(sums, "game.zip");
            return 1;
        } catch (Failure e) {
            CHECK(e.phase == Phase::Integrity);
        }
    }

    QTemporaryDir d;
    for (int mode = 0; mode < 5; mode++) {
        Snapshot s;
        std::vector<Snapshot> events;
        QString expected = QCryptographicHash::hash("abcd", QCryptographicHash::Sha256).toHex();
        try {
            receive(
                mode == 0 ? 0 : 4, mode == 4 ? "bad" : expected, d.filePath(QString::number(mode)),
                s, [&](Snapshot p) { events.push_back(p); },
                [&](Sink write) {
                    write("ab", 0);
                    if (mode == 2)
                        throw Failure{Phase::Interrupted};
                    if (mode != 3)
                        write("cd", 0);
                });
            CHECK(mode < 2);
            CHECK(events.front().phase == (mode ? Phase::Download : Phase::Streaming));
            CHECK(events.back().received == 4);
        } catch (Failure f) {
            CHECK(mode >= 2);
            CHECK(f.phase == (mode == 2 ? Phase::Interrupted : Phase::Integrity));
        }
    }
}
