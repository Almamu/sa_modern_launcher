#include "core/validation/archive_limits.hpp"
#include "io.hpp"
#include <archive.h>
#include <archive_entry.h>
#ifdef Q_OS_WIN
#include <windows.h>
#include <bcrypt.h>
#elif defined(Q_OS_MACOS)
#include <CommonCrypto/CommonDigest.h>
#endif
namespace sa {
QString hashFile(QString path) {
    QFile f(path);
    if (!f.open(QFile::ReadOnly))
        return {};
#ifdef Q_OS_WIN
    // Use the system SHA-256 provider for multi-gigabyte installations.
    // The Windows Qt build can exceed the check deadline with its software hash.
    BCRYPT_HASH_HANDLE handle = nullptr;
    if (BCryptCreateHash(BCRYPT_SHA256_ALG_HANDLE, &handle, nullptr, 0, nullptr, 0, 0) < 0)
        return {};
    auto release = qScopeGuard([&] { BCryptDestroyHash(handle); });
    QByteArray buffer(1024 * 1024, Qt::Uninitialized);
    for (;;) {
        auto count = f.read(buffer.data(), buffer.size());
        if (count < 0)
            return {};
        if (count == 0)
            break;
        if (BCryptHashData(handle, reinterpret_cast<PUCHAR>(buffer.data()),
                           static_cast<ULONG>(count), 0) < 0)
            return {};
    }
    QByteArray result(32, Qt::Uninitialized);
    if (BCryptFinishHash(handle, reinterpret_cast<PUCHAR>(result.data()), 32, 0) < 0)
        return {};
    return result.toHex();
#elif defined(Q_OS_MACOS)
    CC_SHA256_CTX hash;
    if (!CC_SHA256_Init(&hash))
        return {};
    QByteArray buffer(1024 * 1024, Qt::Uninitialized);
    for (;;) {
        auto count = f.read(buffer.data(), buffer.size());
        if (count < 0)
            return {};
        if (count == 0)
            break;
        if (!CC_SHA256_Update(&hash, buffer.constData(), static_cast<CC_LONG>(count)))
            return {};
    }
    unsigned char result[CC_SHA256_DIGEST_LENGTH];
    if (!CC_SHA256_Final(result, &hash))
        return {};
    return QByteArray(reinterpret_cast<const char *>(result), sizeof result).toHex();
#else
    QCryptographicHash h(QCryptographicHash::Sha256);
    if (!h.addData(&f))
        return {};
    return h.result().toHex();
#endif
}
bool safeName(QString name) {
    static const QRegularExpression reserved("^(con|prn|aux|nul|com[0-9]|lpt[0-9])(\\.|$)",
                                             QRegularExpression::CaseInsensitiveOption);
    if (name.toUtf8().size() > 1024 || name.contains('\\') || name.contains(':') ||
        name.contains(QChar::ReplacementCharacter) ||
        name.startsWith(".sa_modern_launcher", Qt::CaseInsensitive))
        return false;
    for (auto part : name.split('/')) {
        if (part.isEmpty() || part.endsWith('.') || part.endsWith(' ') ||
            part.toUtf8().size() > 255 || reserved.match(part).hasMatch())
            return false;
        for (auto ch : part)
            if (ch.unicode() < 32)
                return false;
    }
    return true;
}
QJsonObject readJson(QString path) {
    QFile f(path);
    if (!f.open(QFile::ReadOnly) || f.size() > 64 * 1024 * 1024)
        return {};
    return QJsonDocument::fromJson(f.readAll()).object();
}
void saveJson(QString path, QJsonObject data) {
    QSaveFile f(path);
    auto bytes = QJsonDocument(data).toJson(QJsonDocument::Compact);
    if (!f.open(QFile::WriteOnly) || f.write(bytes) != bytes.size() || !f.commit())
        throw Failure{Phase::Permission, path.toStdString()};
}
QJsonObject unpack(QString file, QString name, QString dest, const std::atomic_bool *stop,
                   QString root, QString expected) {
    if (root.isEmpty())
        root = dest;
    std::unique_ptr<archive, decltype(&archive_read_free)> ar(archive_read_new(),
                                                              archive_read_free);
    auto a = ar.get();
    bool linuxAsset = name.endsWith(".tar.xz"), mac = name.contains("-macos-");
    auto prefix = name.chopped(linuxAsset ? 7 : 4) + "/";
    if (linuxAsset) {
        archive_read_support_filter_xz(a);
        archive_read_support_format_tar(a);
    } else
        archive_read_support_format_zip(a);
    QFile input(file);
    if (!input.open(QFile::ReadOnly) || QFileInfo(input).isSymLink())
        throw Failure{Phase::Integrity};
    if (!expected.isEmpty()) {
        QCryptographicHash sha(QCryptographicHash::Sha256);
        while (!input.atEnd()) {
            if (stop && *stop)
                throw Failure{Phase::Interrupted};
            const auto part = input.read(1024 * 1024);
            if (part.isEmpty())
                throw Failure{Phase::Integrity};
            sha.addData(part);
        }
        if (sha.result().toHex() != expected || !input.seek(0))
            throw Failure{Phase::Integrity};
    }
    if (archive_read_open_fd(a, input.handle(), 65536) != ARCHIVE_OK)
        throw Failure{Phase::Integrity};
    QSet<QString> seen;
    QJsonObject files;
    archive_entry *e;
    int status;
    ArchiveLimits limits;
    while ((status = archive_read_next_header(a, &e)) == ARCHIVE_OK) {
        if (!limits.entry())
            throw Failure{Phase::Integrity};
        if (!archive_entry_pathname(e))
            throw Failure{Phase::Unsafe};
        QString path = QString::fromUtf8(archive_entry_pathname(e));
        if (!mac) {
            if (!path.startsWith(prefix))
                throw Failure{Phase::Unsafe};
            path.remove(0, prefix.size());
        }
        auto type = archive_entry_filetype(e);
        if (type == AE_IFDIR) {
            if (path.isEmpty())
                continue;
            if (path.endsWith('/'))
                path.chop(1);
        }
        auto key = path.normalized(QString::NormalizationForm_C).toCaseFolded();
        if (!safeName(path) || seen.contains(key) || archive_entry_hardlink(e))
            throw Failure{Phase::Unsafe, path.toStdString()};
        seen.insert(key);
        if (type == AE_IFDIR)
            continue;
        bool link = type == AE_IFLNK && mac && path == bundleLink &&
                    QString::fromUtf8(archive_entry_symlink(e)) == linkTarget;
        if (type != AE_IFREG && !link)
            throw Failure{Phase::Unsafe, path.toStdString()};
        qint64 size = archive_entry_size(e);
        if (!limits.reserve(size))
            throw Failure{Phase::Integrity};
        QString output = dest + "/" + path;
        QFile out;
        if (!dest.isEmpty() && !link)
            createOutput(out, root, output);
        QCryptographicHash hash(QCryptographicHash::Sha256);
        char buf[65536];
        qint64 received = 0, n;
        while ((n = archive_read_data(a, buf, sizeof buf)) > 0) {
            if (stop && *stop)
                throw Failure{Phase::Interrupted};
            if ((received += n) > size)
                throw Failure{Phase::Integrity};
            hash.addData(QByteArrayView(buf, n));
            if (out.isOpen() && out.write(buf, n) != n)
                throw Failure{Phase::Space};
        }
        if (n < 0 || received != size)
            throw Failure{Phase::Integrity};
        bool exec = archive_entry_perm(e) & 0111;
        if (out.isOpen())
            finishOutput(out, exec);
        if (link)
            hash.addData(QByteArray(linkTarget));
        files[path] = QJsonObject{{"digest", QString(hash.result().toHex())},
                                  {"size", size},
                                  {"exec", exec},
                                  {"mode", int(archive_entry_perm(e) & 0777)},
                                  {"target", link ? linkTarget : ""},
                                  {"link", link},
                                  {"required", !(path.endsWith(".pdb") || path.endsWith(".txt") ||
                                                 path.startsWith("licences/"))}};
    }
    if (status != ARCHIVE_EOF || files.isEmpty())
        throw Failure{Phase::Integrity};
    if (files.value(bundleLink).toObject()["link"].toBool()) {
        auto target = QString("gtasa-pc.app/Contents/Frameworks/") + linkTarget;
        if (!files.contains(target))
            throw Failure{Phase::Unsafe};
#ifdef Q_OS_MACOS
        if (!dest.isEmpty())
            createBundleLink(root, dest + "/" + bundleLink);
#endif
    }
    return files;
}
} // namespace sa
