#include "root.hpp"
#include "core/events.hpp"
#include <QFile>
#include <QFileInfo>
#include <QDir>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>
#endif
namespace sa {
Lock::Lock(const QString &root) {
#ifdef _WIN32
    auto h = CreateFileW(root.toStdWString().c_str(), FILE_READ_ATTRIBUTES,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
                         OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    BY_HANDLE_FILE_INFORMATION info{};
    bool ok = GetFileInformationByHandle(h, &info);
    CloseHandle(h);
    if (!ok)
        throw Failure{Phase::Permission};
    auto key = QString("Local\\sa-modern-%1-%2-%3")
                   .arg(info.dwVolumeSerialNumber)
                   .arg(info.nFileIndexHigh)
                   .arg(info.nFileIndexLow);
    HANDLE mutex = CreateMutexW(nullptr, FALSE, key.toStdWString().c_str());
    if (!mutex || GetLastError() == ERROR_ALREADY_EXISTS) {
        if (mutex)
            CloseHandle(mutex);
        throw Failure{Phase::Busy};
    }
    handle = reinterpret_cast<intptr_t>(mutex);
#else
    handle = open(QFile::encodeName(root), O_RDONLY | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
    if (handle < 0)
        throw Failure{Phase::Permission};
    if (flock(handle, LOCK_EX | LOCK_NB)) {
        close(handle);
        throw Failure{Phase::Busy};
    }
#endif
}
Lock::~Lock() {
#ifdef _WIN32
    CloseHandle(reinterpret_cast<HANDLE>(handle));
#else
    close(handle);
#endif
}
} // namespace sa

namespace sa {
QString directoryIdentity(const QString &path) {
    QFileInfo file(path);
    if (!file.isDir() || file.isSymLink() || file.isJunction() ||
        file.canonicalFilePath() != QDir::cleanPath(file.absoluteFilePath()))
        return {};
#ifdef Q_OS_WIN
    auto handle =
        CreateFileW(path.toStdWString().c_str(), FILE_READ_ATTRIBUTES,
                    FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                    FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
        return {};
    BY_HANDLE_FILE_INFORMATION info{};
    auto ok = GetFileInformationByHandle(handle, &info);
    CloseHandle(handle);
    if (!ok || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT))
        return {};
    return QString("%1:%2:%3")
        .arg(info.dwVolumeSerialNumber)
        .arg(info.nFileIndexHigh)
        .arg(info.nFileIndexLow);
#else
    struct stat info{};
    if (lstat(QFile::encodeName(path), &info) || !S_ISDIR(info.st_mode))
        return {};
    return QString("%1:%2").arg(qulonglong(info.st_dev)).arg(qulonglong(info.st_ino));
#endif
}
} // namespace sa

#include <QMap>
namespace sa {
RootLocks::RootLocks(const QStringList &paths) {
    QMap<QString, QString> order;
    for (const auto &path : paths) {
        auto id = directoryIdentity(path);
        if (id.isEmpty() || order.contains(id))
            throw Failure{Phase::Unsafe};
        order.insert(id, path);
    }
    for (auto it = order.cbegin(); it != order.cend(); ++it) {
        locks.push_back(std::make_unique<Lock>(it.value()));
        if (directoryIdentity(it.value()) != it.key())
            throw Failure{Phase::Unsafe};
    }
}
} // namespace sa
