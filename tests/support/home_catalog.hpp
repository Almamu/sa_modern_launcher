#pragma once
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <chrono>

namespace fixture {
// A script for an injected test transport. Deliver delayed replies by advancing
// the test clock, including after supersession, without sleeping or making requests.
struct CatalogReply {
    QByteArray body, link;
    int status = 200;
    std::chrono::milliseconds delay{};
};

struct HomeCatalog {
    static QString releases() {
        return QStringLiteral("https://api.github.com/repos/Almamu/sa_modern/releases");
    }
    static QString page(int n) { return releases() + "?per_page=30&page=" + QString::number(n); }
    static QString notes(int id) { return releases() + "/" + QString::number(id); }
    static QByteArray next(int n) { return "<" + page(n).toUtf8() + ">; rel=\"next\""; }
    static QJsonObject asset(int id, QString name) {
        return {{"id", id}, {"name", name}, {"state", "uploaded"}, {"size", 4096}};
    }
    static QJsonObject release(int id, QString tag, QString build) {
        const auto suffix = build.startsWith("linux-") ? ".tar.xz" : ".zip";
        const auto filename = "gtasa-pc-" + tag + "-" + build + suffix;
        return {
            {"id", id},
            {"tag_name", tag},
            {"draft", false},
            {"prerelease", false},
            {"published_at", "2026-12-30T09:00:00Z"},
            {"updated_at", "2026-12-31T12:00:00Z"},
            {"body", "## Changes for " + tag + "\n\n- Updated controls\n- Fixed text"},
            {"assets", QJsonArray{asset(10 * id + 1, filename), asset(10 * id + 2, "SHA256SUMS")}}};
    }

    QMap<QString, CatalogReply> responses;
    void setPage(int number, QJsonArray rows, QByteArray link = {}) {
        responses[page(number)] = {QJsonDocument(rows).toJson(QJsonDocument::Compact), link};
    }
    void setNotes(QJsonObject row, std::chrono::milliseconds delay = {}) {
        responses[notes(row["id"].toInt())] = {
            QJsonDocument(row).toJson(QJsonDocument::Compact), {}, 200, delay};
    }
    void failPage(int number, int status = 503) {
        responses[page(number)] = {R"({"message":"Listing interrupted"})", {}, status};
    }

    // Only v1.10.0, v1.9.0, v1.2.0 qualify, in that numeric order.
    explicit HomeCatalog(QString build = "linux-x86-64") {
        auto old = release(102, "v1.2.0", build);
        old["body"] = QJsonValue::Null;
        auto previous = release(109, "v1.9.0", build);
        auto latest = release(110, "v1.10.0", build);
        latest["body"] = "## Fixes\n\n- One\n- Two\n\n![image](https://example.invalid/x)"
                         "\n<script>neverRun()</script>\n[file](file:///private)";
        auto draft = release(111, "v1.11.0", build);
        draft["draft"] = true;
        auto preview = release(112, "v1.12.0", build);
        preview["prerelease"] = true;
        auto noSums = release(113, "v1.13.0", build);
        noSums["assets"] = QJsonArray{noSums["assets"].toArray().first()};
        auto other =
            release(114, "v1.14.0", build == "windows-x64" ? "linux-x86-64" : "windows-x64");
        auto conflicting = release(115, "v1.15.0", build);
        auto assets = conflicting["assets"].toArray();
        assets.append(asset(1153, assets.first().toObject()["name"].toString()));
        conflicting["assets"] = assets;
        auto ambiguous = release(116, "v1.16.0", build);
        QJsonArray first{previous,
                         old,
                         draft,
                         preview,
                         noSums,
                         other,
                         conflicting,
                         ambiguous,
                         release(117, "v01.17.0", build),
                         release(118, "v4294967296.0.0", build)};
        while (first.size() < 30) {
            auto hidden =
                release(200 + first.size(), "v2.0." + QString::number(first.size()), build);
            hidden["draft"] = true;
            first.append(hidden);
        }
        setPage(1, first, next(2));
        setPage(2, {latest, previous, release(119, "v1.16.0", build)});
        setNotes(old);
        setNotes(previous, std::chrono::milliseconds{400});
        setNotes(latest, std::chrono::milliseconds{10});
    }
};
} // namespace fixture
