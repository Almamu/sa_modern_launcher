#include "../support/session_fixture.hpp"
#include "adapters/io.hpp"
using namespace sa;
int main() {
    for (auto platform : {"linux-x86-64", "linux-i386", "linux-aarch64", "windows-x86",
                          "windows-x64", "macos-universal", "macos-arm64"}) {
        auto name = assetName("v1.0.0", platform);
        QJsonObject a{{"id", 42}, {"name", name}, {"state", "uploaded"}, {"size", 100}};
        QJsonObject m{{"tag_name", "v1.0.0"},
                      {"id", 1},
                      {"draft", false},
                      {"prerelease", false},
                      {"assets", QJsonArray{a}}};
        CHECK(discover(m, platform).assetId == 42);
        QJsonObject sums{{"id", 43}, {"name", "SHA256SUMS"}, {"state", "uploaded"}};
        m["assets"] = QJsonArray{a, sums};
        CHECK(discover(m, platform).checksumsId == 43);
        m["assets"] = QJsonArray{a, sums, sums};
        CHECK(!discover(m, platform).checksumsId);
        CHECK(!discover(m, "other").assetId);
        m["assets"] = QJsonArray{a, a};
        CHECK(!discover(m, platform).assetId);
        m["assets"] = QJsonArray{a, sums};
        m["draft"] = true;
        CHECK(discover(m, platform).tag.empty());
        m["draft"] = false;
        CHECK(discover(m, platform).platform == platform);
        m["prerelease"] = true;
        CHECK(discover(m, platform).tag.empty());
        m["prerelease"] = false;
        m["tag_name"] = "main";
        CHECK(discover(m, platform).tag.empty());
    }
    QJsonObject apple{{"tag_name", "v1.0.0"}, {"id", 1}, {"draft", false}, {"prerelease", false}};
    QJsonObject arm{{"name", assetName("v1.0.0", "macos-arm64")}, {"id", 2}, {"state", "uploaded"}};
    QJsonObject universal{
        {"name", assetName("v1.0.0", "macos-universal")}, {"id", 3}, {"state", "uploaded"}};
    apple["assets"] = QJsonArray{arm};
    CHECK(discoverAppleSilicon(apple).assetId == 2);
    CHECK(!discover(apple, "macos-universal").assetId);
    apple["assets"] = QJsonArray{arm, universal};
    CHECK(discoverAppleSilicon(apple).assetId == 3);
    CHECK(discover(apple, "macos-arm64").assetId == 2);
    apple["assets"] = QJsonArray{arm, universal, universal};
    CHECK(!discoverAppleSilicon(apple).assetId);
}
