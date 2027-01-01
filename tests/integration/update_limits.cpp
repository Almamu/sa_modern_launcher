#include "../support/session_fixture.hpp"
#include "adapters/update.hpp"
#include "core/validation/archive_limits.hpp"
using namespace sa;
int main() {
    ArchiveLimits limits;
    ArchiveLimits edge;
    CHECK(edge.reserve(ArchiveLimits::maxFile));
    CHECK(!edge.reserve(ArchiveLimits::maxFile + 1));
    for (int i = 0; i < 100000; ++i)
        CHECK(limits.entry());
    CHECK(!limits.entry());
    CHECK(!limits.reserve(-1));
    CHECK(!limits.reserve((2LL << 30) + 1));
    for (int i = 0; i < 4; i++)
        CHECK(limits.reserve(2LL << 30));
    CHECK(!limits.reserve(1));
    CHECK(safeName(QString(255, 'a')));
    CHECK(!safeName(QString(256, 'a')));
    for (auto n : {"../x", "/x", "x/../../file", "C:stuff", "NUL", "a\\b", ".sa_modern_launcher/x"})
        CHECK(!safeName(n));
    auto prefix = QString(255, 'a') + "/";
    CHECK(safeName(prefix.repeated(3) + QString(254, 'x') + "/b"));
    CHECK(!safeName(prefix.repeated(3) + QString(254, 'x') + "/bc"));
    QTemporaryDir d;
    Store store(d.path());
    QDir().mkdir(store.base);
    try {
        store.prepare();
        return 1;
    } catch (Failure &) {
    }
}
