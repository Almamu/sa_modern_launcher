#include "../support/host_fixture.hpp"
#include "adapters/platform/trust.hpp"
using namespace sa;
int main() {
    fixture::Host host;
    EvidenceStore store{[&](QString key) { return host.read(key); },
                        [&](QString key, QByteArray value) { return host.save(key, value); }};
    auto id = QStringLiteral("v8.9.0/linux-x86-64");
    QJsonObject files{{"game", QJsonObject{{"digest", QString(64, 'a')}, {"mode", 0755}}}};
    auto proof = inventoryProof(id, QString(64, 'b'), files);
    CHECK(!store.matches(id, proof));
    CHECK(store.remember(id, proof));
    CHECK(store.matches(id, proof));
    CHECK(!store.matches(id, inventoryProof(id, QString(64, 'c'), files)));
    files["extra"] = true;
    CHECK(!store.matches(id, inventoryProof(id, QString(64, 'b'), files)));
    host.locked = true;
    CHECK(!store.matches(id, proof) && !store.remember(id, proof));
    host.locked = false;
    host.device = "two";
    CHECK(!store.matches(id, proof));
    host.device = "one";
    host.account = "bob";
    CHECK(!store.matches(id, proof));
    CHECK(!store.matches(id, {}));
}
