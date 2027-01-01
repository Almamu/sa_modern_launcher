#include "adapters/platform/root.hpp"
#include "../support/session_fixture.hpp"
#include "adapters/update.hpp"
using namespace sa;
template <class F> void rejected(F fn) {
    try {
        fn();
    } catch (const Failure &) {
        return;
    }
    CHECK(false);
}
int main() {
    QTemporaryDir d, other;
    auto root = QFileInfo(d.path()).canonicalFilePath();
    auto pinned = directoryIdentity(root);
    CHECK(!pinned.isEmpty());
    CHECK(directoryIdentity(other.path()) != pinned);
    auto file = root + "/stage/nested/player";
    QFile f;
    createOutput(f, root, file);
    CHECK(f.write("game") == 4);
    finishOutput(f, true);
    f.close();
    rejected([&] { createOutput(f, root, file); });
    rejected([&] { createOutput(f, root, root + "/../escape"); });
    rejected([&] { createOutput(f, root, root + "/bad/../../escape"); });
    rejected([&] { createOutput(f, root, root + "/NUL"); });
    auto dest = root + "/live/player";
    safeMove(root, file, dest);
    CHECK(hashFile(dest) == QCryptographicHash::hash("game", QCryptographicHash::Sha256).toHex());
#ifdef Q_OS_MACOS
    auto link = root + "/" + bundleLink;
    auto sibling = QFileInfo(link).absolutePath() + "/" + linkTarget;
    createOutput(f, root, sibling);
    CHECK(f.write("library") == 7);
    finishOutput(f, false);
    f.close();
    createBundleLink(root, link);
    QJsonObject record{
        {"link", true},
        {"size", 0},
        {"digest",
         QString(QCryptographicHash::hash(linkTarget, QCryptographicHash::Sha256).toHex())}};
    CHECK(matchesInstalled(root, bundleLink, record));
    CHECK(QFile::remove(link));
    CHECK(QFile::link(sibling, link));
    CHECK(!matchesInstalled(root, bundleLink, record));
    if (QFileInfo::exists(root + "/LIVE/player"))
        CHECK(digestAt(root, "LIVE/player") == hashFile(dest));
    CHECK(QFile::link(root + "/live", root + "/alias"));
    CHECK(digestAt(root, "alias/player").isEmpty());
#endif
#ifndef Q_OS_WIN
    CHECK(QFileInfo(dest).isExecutable());
    CHECK(QFile::link(other.path(), root + "/link"));
    rejected([&] { createOutput(f, root, root + "/link/out"); });
    rejected([&] { safeMove(root, dest, root + "/link/out"); });
#else
    // A junction is a directory reparse point even without symlink privileges.
    auto junction = root + "/link";
    CHECK(QProcess::execute("cmd.exe",
                            {"/d", "/c", "mklink", "/J", QDir::toNativeSeparators(junction),
                             QDir::toNativeSeparators(other.path())}) == 0);
    rejected([&] { createOutput(f, root, root + "/link/out"); });
    rejected([&] { safeMove(root, dest, root + "/link/out"); });
    CHECK(QDir().rmdir(junction));
#endif
    CHECK(directoryIdentity(root + "/link").isEmpty());
    CHECK(!QFileInfo::exists(other.filePath("out")));
    createOutput(f, root, file);
    finishOutput(f, false);
    f.close();
    rejected([&] { safeMove(root, file, dest); });
    CHECK(QFileInfo(dest).size() == 4);
    CHECK(QFileInfo(file).size() == 0);
}
