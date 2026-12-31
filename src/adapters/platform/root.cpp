#include "root.hpp"
#include "core/events.hpp"
#include <QFile>
#ifdef _WIN32
#include <windows.h>
#else
#include <fcntl.h>
#include <sys/file.h>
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
