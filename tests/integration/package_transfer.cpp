#include "../support/host_fixture.hpp"
#include "../support/package_fixture.hpp"
#include "adapters/transfer.hpp"
using namespace sa;
int main() {
    fixture::Installation a, b;
    fixture::Host host;
    EvidenceStore trust{[&](QString k) { return host.read(k); },
                        [&](QString k, QByteArray v) { return host.save(k, v); }};
    Library origin(a.library, trust), destination(b.library, trust);
    fixture::Package p(a.root + "/incoming", "v8.10.0", platform());
    Release r{"v8.10.0", p.name.toStdString(),    "", 1, 2, quint64(QFileInfo(p.path).size()),
              3,         platform().toStdString()};
    auto original = origin.retain(r, p.path, p.sums, p.digest);
    auto from = resolveStorage(Distribution::Portable, a.root, {}, {}, {});
    auto to = resolveStorage(Distribution::Installed, a.root, a.root + "/config", a.root + "/user",
                             a.root + "/cache");
    for (int attempt = 0; attempt < 2; ++attempt) {
        int completed = 0;
        transferManaged(from, to, {original}, false, [&](int count) { completed = count; });
        CHECK(completed == 1);
    }
    auto share = a.root + "/share";
    CHECK(QDir().mkdir(share));
    auto exported = exportArchives({original}, share, false);
    CHECK(exported.added == 1);
    auto incoming = readPackage(share + "/" + p.digest + "-" + p.name);
    host.device = "two";
    CHECK(!destination.trusts(p.name, p.digest, original.inventory));
    try {
        importArchive(destination, incoming, QString(64, 'a'));
        CHECK(false);
    } catch (Failure) {
    }
    fixture::Package alternate(a.root + "/modified", "v8.10.0", platform(), fixture::Fault::None,
                               "different");
    auto substitution = incoming;
    substitution.path = alternate.path;
    substitution.digest = alternate.digest;
    substitution.sums = alternate.sums;
    substitution.release.size = QFileInfo(alternate.path).size();
    try {
        importArchive(destination, substitution, p.digest);
        CHECK(false);
    } catch (Failure error) {
        CHECK(error.phase == Phase::Integrity);
    }
    CHECK(importArchive(destination, incoming, p.digest));
    CHECK(!importArchive(destination, incoming, p.digest));
    auto local = destination.find(r);
    fixture::write(local.path, "damaged");
    CHECK(importArchive(destination, incoming, p.digest));
    CHECK(hashFile(local.path) == p.digest);
    CHECK(QDir(b.library).entryList({"damaged-*"}, QDir::Dirs).size() == 1);
    // Simulate process loss after quarantining the previous bytes.
    fixture::write(local.path, "damaged again");
    const auto journal = b.library + "/.replacing-" + p.digest + ".json";
    saveJson(journal, {{"schema", 1}, {"asset", p.name}, {"sha256", p.digest}});
    CHECK(QDir().rename(QFileInfo(local.path).absolutePath(), b.library + "/damaged-interrupted"));
    CHECK(importArchive(destination, incoming, p.digest));
    CHECK(!QFileInfo::exists(journal));
    CHECK(hashFile(local.path) == p.digest);
    CHECK(QFileInfo::exists(b.library + "/damaged-interrupted/" + p.name));
    auto forged = incoming;
    forged.release.tag = "v90.0.0";
    try {
        importArchive(destination, forged, p.digest);
        CHECK(false);
    } catch (Failure) {
    }
    CHECK(exportArchives({original}, share, true).added == 0);
    host.locked = true;
    CHECK(Library(b.library, trust).verified().isEmpty());
}
