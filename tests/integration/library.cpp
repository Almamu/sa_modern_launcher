#include "../support/host_fixture.hpp"
#include "../support/package_fixture.hpp"
#include "adapters/library.hpp"
using namespace sa;
int main() {
    fixture::Installation f;
    fixture::Host host;
    EvidenceStore trust{[&](QString k) { return host.read(k); },
                        [&](QString k, QByteArray v) { return host.save(k, v); }};
    Library library(f.library, trust);
    QStringList retained;
    for (auto tag : {"v8.9.0", "v8.10.0"})
        for (auto arch : {"windows-x64", "linux-x86-64"}) {
            fixture::Package p(f.root + "/downloads", tag, arch);
            Release r{tag,
                      p.name.toStdString(),
                      "sha256:" + p.digest.toStdString(),
                      1,
                      2,
                      quint64(QFileInfo(p.path).size()),
                      3,
                      arch};
            auto saved = library.retain(r, p.path, p.sums, p.digest);
            CHECK(hashFile(saved.path) == p.digest);
            CHECK(library.retain(r, p.path, p.sums, p.digest).path == saved.path);
            CHECK(library.find(r).path == saved.path);
            retained << saved.path;
            fixture::write(p.path, "bad");
            try {
                library.retain(r, p.path, p.sums, p.digest);
                CHECK(false);
            } catch (Failure e) {
                CHECK(e.phase == Phase::Integrity);
            }
        }
    try {
        requireSpace(500, 1);
        CHECK(false);
    } catch (Failure e) {
        CHECK(e.phase == Phase::Space);
    }
    for (auto path : retained)
        CHECK(QFileInfo::exists(path));
    auto old = library.verified().first();
    CHECK(library.pending().size() == 4);
    QStringList order;
    library.verified(nullptr, [&](const SavedPackage &p) { order << q(p.release.tag); }, "v8.9.0");
    CHECK(order == QStringList({"v8.9.0", "v8.9.0", "v8.10.0", "v8.10.0"}));
    auto name = q(old.release.asset);
    auto oldProof = inventoryProof(name, old.digest, old.inventory);
    host.records.clear();
    CHECK(host.save(name, oldProof));
    Library legacy(f.library, trust);
    CHECK(legacy.find(old.release).digest == old.digest);
    CHECK(!legacy.trusts(name, old.digest, QJsonObject{{"changed", true}}));
    fixture::Package next(f.root + "/new", q(old.release.tag), q(old.release.platform),
                          fixture::Fault::None, "replacement");
    auto replacement = old.release;
    ++replacement.assetId;
    replacement.digest = "sha256:" + next.digest.toStdString();
    replacement.size = QFileInfo(next.path).size();
    CHECK(!legacy.trusts(name, next.digest, old.inventory));
    auto saved = legacy.retain(replacement, next.path, next.sums, next.digest);
    CHECK(saved.digest == next.digest && saved.digest != old.digest);
    CHECK(host.read(name) == oldProof);
    Library reopened(f.library, trust);
    CHECK(reopened.find(old.release).digest == old.digest);
    CHECK(reopened.find(replacement).digest == next.digest);
    auto ambiguous = replacement;
    ambiguous.digest.clear();
    ambiguous.size = ambiguous.assetId = 0;
    CHECK(reopened.find(ambiguous).path.isEmpty());
    std::atomic_bool stop = false;
    int published = 0;
    try {
        reopened.verified(&stop, [&](const SavedPackage &p) {
            CHECK(p.release.digest == "sha256:" + p.digest.toStdString());
            ++published;
            stop = true;
        });
        CHECK(false);
    } catch (Failure e) {
        CHECK(e.phase == Phase::Interrupted && published == 1);
    }
    host.locked = true;
    CHECK(Library(f.library, trust).pending().size() == 5);
    CHECK(Library(f.library, trust).verified().isEmpty());
    return 0;
}
