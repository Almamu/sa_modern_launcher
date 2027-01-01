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
    host.locked = true;
    CHECK(Library(f.library, trust).verified().isEmpty());
    return 0;
}
