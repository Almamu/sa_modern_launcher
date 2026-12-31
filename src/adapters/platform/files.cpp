#include "adapters/update.hpp"
#ifdef Q_OS_WIN
#include "windows_files.hpp"
#include <fcntl.h>
#include <io.h>
#else
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
namespace sa {
void syncPath(QString path) {
#ifdef Q_OS_WIN
    if (QFileInfo(path).isDir())
        return;
    QFile f(path);
    if (!f.open(QFile::ReadWrite) ||
        !FlushFileBuffers(reinterpret_cast<HANDLE>(_get_osfhandle(f.handle()))))
        throw Failure{Phase::Permission};
#else
    int fd = open(QFile::encodeName(path), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
    if (fd < 0)
        throw Failure{Phase::Permission};
    int result = fsync(fd);
    close(fd);
    if (result)
        throw Failure{Phase::Permission};
#endif
}
static QStringList partsFor(const QString &root, const QString &path) {
    if (root.isEmpty() || !QDir::isAbsolutePath(root) || !path.startsWith(root + "/") ||
        QDir::cleanPath(path) != path)
        throw Failure{Phase::Unsafe};
    auto parts = path.mid(root.size() + 1).split('/');
    for (const auto &part : parts)
        if (part != ".sa_modern_launcher" && !safeName(part))
            throw Failure{Phase::Unsafe};
    return parts;
}
#ifdef Q_OS_WIN
struct Parent {
    std::vector<win::Handle> chain;
    std::wstring leaf;
    HANDLE handle() const { return chain.back().get(); }
    Parent(QString root, QString path, bool create) {
        auto parts = partsFor(root, path);
        leaf = parts.takeLast().toStdWString();
        chain.push_back(win::openRoot(QDir::toNativeSeparators(root).toStdWString()));
        for (const auto &part : parts)
            chain.push_back(win::directory(handle(), part.toStdWString(), create));
    }
};
#else
struct Parent {
    int fd = -1;
    QByteArray leaf;
    Parent(QString root, QString path, bool create) {
        auto parts = partsFor(root, path);
        leaf = QFile::encodeName(parts.takeLast());
        int flags = O_DIRECTORY | O_NOFOLLOW | O_RDONLY | O_CLOEXEC;
        int current = open(QFile::encodeName(root), flags);
        if (current < 0)
            throw Failure{Phase::Permission};
        struct stat base{};
        if (fstat(current, &base)) {
            close(current);
            throw Failure{Phase::Permission};
        }
        for (auto part : parts) {
            auto name = QFile::encodeName(part);
            int child = openat(current, name.constData(), flags);
            if (child < 0 && errno == ENOENT && create &&
                mkdirat(current, name.constData(), 0755) == 0) {
                if (fsync(current)) {
                    close(current);
                    throw Failure{Phase::Permission};
                }
                child = openat(current, name.constData(), flags);
            }
            close(current);
            if (child < 0)
                throw Failure{Phase::Unsafe};
            struct stat info{};
            if (fstat(child, &info) || info.st_dev != base.st_dev) {
                close(child);
                throw Failure{Phase::Unsafe};
            }
            current = child;
        }
        fd = current;
    }
    ~Parent() { close(fd); }
};
#endif
void createOutput(QFile &out, QString root, QString path) {
#ifdef Q_OS_WIN
    int fd;
    try {
        Parent dest(root, path, true);
        auto file = win::create(dest.handle(), dest.leaf);
        fd = _open_osfhandle(reinterpret_cast<intptr_t>(file.get()),
                             _O_BINARY | _O_WRONLY | _O_NOINHERIT);
        if (fd >= 0)
            file.release();
    } catch (win::Error) {
        throw Failure{Phase::Unsafe, path.toStdString()};
    }
#else
    Parent dest(root, path, true);
    int fd = openat(dest.fd, dest.leaf.constData(),
                    O_WRONLY | O_CREAT | O_EXCL | O_NOFOLLOW | O_CLOEXEC, 0644);
    if (fd >= 0 && fsync(dest.fd)) {
        close(fd);
        throw Failure{Phase::Permission};
    }
#endif
    if (fd < 0)
        throw Failure{Phase::Permission, path.toStdString()};
    if (!out.open(fd, QIODevice::WriteOnly, QFileDevice::AutoCloseHandle)) {
#ifdef Q_OS_WIN
        _close(fd);
#else
        close(fd);
#endif
        throw Failure{Phase::Permission};
    }
}
void finishOutput(QFile &out, bool executable) {
    if (!out.flush())
        throw Failure{Phase::Space};
#ifdef Q_OS_WIN
    (void)executable;
    if (!FlushFileBuffers(reinterpret_cast<HANDLE>(_get_osfhandle(out.handle()))))
        throw Failure{Phase::Permission};
#else
    int fd = out.handle();
    struct stat mode{};
    if (fstat(fd, &mode) || (executable && fchmod(fd, (mode.st_mode & 0777) | S_IXUSR)) ||
        fsync(fd))
        throw Failure{Phase::Permission};
#endif
}
#ifdef Q_OS_MACOS
void createBundleLink(QString root, QString path) {
    Parent dest(root, path, false);
    struct stat st{};
    if (fstatat(dest.fd, linkTarget, &st, AT_SYMLINK_NOFOLLOW) || !S_ISREG(st.st_mode) ||
        symlinkat(linkTarget, dest.fd, dest.leaf.constData()) || fsync(dest.fd))
        throw Failure{Phase::Unsafe};
}
#endif
void safeMove(QString root, QString from, QString to) {
#ifdef Q_OS_WIN
    try {
        Parent src(root, from, false), dst(root, to, true);
        win::move(src.handle(), src.leaf, dst.handle(), dst.leaf);
    } catch (win::Error e) {
        throw Failure{e.code == 0xc0000043UL ? Phase::Locked : Phase::Unsafe, to.toStdString()};
    }
#else
    Parent src(root, from, false), dst(root, to, true);
    struct stat st{};
    if (fstatat(src.fd, src.leaf.constData(), &st, AT_SYMLINK_NOFOLLOW) ||
        (!S_ISREG(st.st_mode) && !S_ISDIR(st.st_mode)))
        throw Failure{Phase::Unsafe};
#ifdef Q_OS_LINUX
    int rc =
        renameat2(src.fd, src.leaf.constData(), dst.fd, dst.leaf.constData(), RENAME_NOREPLACE);
#else
    int rc = renameatx_np(src.fd, src.leaf.constData(), dst.fd, dst.leaf.constData(), RENAME_EXCL);
#endif
    struct stat installed{};
    if (rc)
        throw Failure{Phase::Permission};
    if (fstatat(dst.fd, dst.leaf.constData(), &installed, AT_SYMLINK_NOFOLLOW) ||
        installed.st_dev != st.st_dev || installed.st_ino != st.st_ino)
        throw Failure{Phase::Unsafe};
    if (fsync(src.fd) || fsync(dst.fd))
        throw Failure{Phase::Permission};
#endif
}
} // namespace sa
