#pragma once
#include "installation_fixture.hpp"
#include <archive.h>
#include <archive_entry.h>

namespace fixture {
enum class Fault { None, Traversal, Duplicate, Truncated, WrongSum };
struct Package {
    QString name, path, digest;
    QByteArray sums;
    Package(QString dir, QString tag, QString host, Fault fault = Fault::None,
            QByteArray program = {}, QByteArray data = "release")
        : name(sa::assetName(tag, host)), path(dir + "/" + name) {
        CHECK(QDir().mkpath(dir));
        const bool tar = name.endsWith(".tar.xz"), mac = host.startsWith("macos");
        const QString prefix = mac ? QString{} : name.chopped(tar ? 7 : 4) + "/";
        QFile out(path);
        CHECK(out.open(QIODevice::WriteOnly));
        std::unique_ptr<archive, decltype(&archive_write_free)> writer(archive_write_new(),
                                                                       archive_write_free);
        auto a = writer.get();
        if (tar) {
            CHECK(archive_write_add_filter_xz(a) == ARCHIVE_OK);
            CHECK(archive_write_set_format_pax_restricted(a) == ARCHIVE_OK);
        } else
            CHECK(archive_write_set_format_zip(a) == ARCHIVE_OK);
        CHECK(archive_write_open_fd(a, out.handle()) == ARCHIVE_OK);
        auto add = [&](QString leaf, QByteArray bytes, bool executable = false) {
            std::unique_ptr<archive_entry, decltype(&archive_entry_free)> entry(archive_entry_new(),
                                                                                archive_entry_free);
            auto e = entry.get();
            archive_entry_set_pathname(e, (prefix + leaf).toUtf8().constData());
            archive_entry_set_size(e, bytes.size());
            archive_entry_set_filetype(e, AE_IFREG);
            archive_entry_set_perm(e, executable ? 0755 : 0644);
            CHECK(archive_write_header(a, e) == ARCHIVE_OK);
            CHECK(archive_write_data(a, bytes.data(), bytes.size()) == bytes.size());
        };
        add(mac   ? "gtasa-pc.app/Contents/MacOS/gtasa-pc"
            : tar ? "gta_sa"
                  : "gta_sa.exe",
            program.isEmpty() ? tag.toUtf8() : program, true);
        if (mac)
            add("gtasa-pc.app/Contents/Info.plist", "<plist><dict/></plist>");
        add("data/gta.dat", data);
        if (fault == Fault::Traversal)
            add("../escape", "bad");
        if (fault == Fault::Duplicate)
            add("DATA/gta.dat", "duplicate");
        CHECK(archive_write_close(a) == ARCHIVE_OK);
        out.close();
        digest = sa::hashFile(path);
        CHECK(digest.size() == 64);
        sums = (fault == Fault::WrongSum ? QByteArray(64, '0') : digest.toLatin1()) + "  " +
               name.toUtf8() + "\n";
        write(dir + "/SHA256SUMS", sums);
        if (fault == Fault::Truncated)
            CHECK(QFile::resize(path, 8));
    }
};
} // namespace fixture
