#pragma once
#include <cstring>
#include <memory>
#include <string>
#include <vector>
#include <windows.h>
#include <winternl.h>

namespace sa::win {
struct Error {
    ULONG code;
};
struct Close {
    void operator()(HANDLE h) const {
        if (h != INVALID_HANDLE_VALUE)
            CloseHandle(h);
    }
};
using Handle = std::unique_ptr<void, Close>;

inline BY_HANDLE_FILE_INFORMATION identity(HANDLE h) {
    BY_HANDLE_FILE_INFORMATION info{};
    if (!GetFileInformationByHandle(h, &info))
        throw Error{GetLastError()};
    if (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
        throw Error{ERROR_CANT_ACCESS_FILE};
    return info;
}
inline Handle openRoot(const std::wstring &path) {
    Handle root(CreateFileW(path.c_str(), FILE_TRAVERSE | FILE_READ_ATTRIBUTES,
                            FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                            FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr));
    if (!(identity(root.get()).dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
        throw Error{ERROR_DIRECTORY};
    return root;
}
inline void component(const std::wstring &name) {
    if (name.empty() || name.size() > 255 || name.back() == L'.' || name.back() == L' ' ||
        name.find_first_of(L"/\\:") != std::wstring::npos || name.find(L'\0') != std::wstring::npos)
        throw Error{ERROR_INVALID_NAME};
}
// Open exactly one component relative to an already verified parent. Keep
// directories pinned without delete sharing while resolving descendants.
inline Handle child(HANDLE parent, const std::wstring &name, ACCESS_MASK access, ULONG disposition,
                    ULONG options) {
    component(name);
    using Open = NTSTATUS(NTAPI *)(PHANDLE, ACCESS_MASK, POBJECT_ATTRIBUTES, PIO_STATUS_BLOCK,
                                   PLARGE_INTEGER, ULONG, ULONG, ULONG, ULONG, PVOID, ULONG);
    static auto open =
        reinterpret_cast<Open>(GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtCreateFile"));
    if (!open)
        throw Error{ERROR_PROC_NOT_FOUND};
    auto length = static_cast<USHORT>(name.size() * sizeof(wchar_t));
    UNICODE_STRING leaf{length, length, const_cast<wchar_t *>(name.data())};
    OBJECT_ATTRIBUTES attr{};
    attr.Length = sizeof(attr);
    attr.RootDirectory = parent;
    attr.ObjectName = &leaf;
    attr.Attributes = OBJ_CASE_INSENSITIVE;
    HANDLE h = nullptr;
    IO_STATUS_BLOCK io{};
    auto status =
        open(&h, access | FILE_READ_ATTRIBUTES | SYNCHRONIZE, &attr, &io, nullptr,
             FILE_ATTRIBUTE_NORMAL, FILE_SHARE_READ | FILE_SHARE_WRITE, disposition,
             options | FILE_OPEN_REPARSE_POINT | FILE_SYNCHRONOUS_IO_NONALERT, nullptr, 0);
    if (status < 0)
        throw Error{static_cast<ULONG>(status)};
    Handle result(h);
    if (identity(h).dwVolumeSerialNumber != identity(parent).dwVolumeSerialNumber)
        throw Error{ERROR_NOT_SAME_DEVICE};
    return result;
}
inline Handle directory(HANDLE parent, const std::wstring &name, bool create) {
    return child(parent, name, FILE_TRAVERSE, create ? FILE_OPEN_IF : FILE_OPEN,
                 FILE_DIRECTORY_FILE);
}
inline Handle create(HANDLE parent, const std::wstring &name) {
    return child(parent, name, GENERIC_WRITE, FILE_CREATE,
                 FILE_NON_DIRECTORY_FILE | FILE_WRITE_THROUGH);
}
inline void move(HANDLE source, const std::wstring &name, HANDLE dest, const std::wstring &target) {
    component(target);
    auto file = child(source, name, DELETE, FILE_OPEN, FILE_WRITE_THROUGH);
    auto before = identity(file.get());
    if (before.dwVolumeSerialNumber != identity(dest).dwVolumeSerialNumber)
        throw Error{ERROR_NOT_SAME_DEVICE};
    // FileRenameInformation uses a destination directory handle and never replaces an existing
    // leaf.
    using Set = NTSTATUS(NTAPI *)(HANDLE, PIO_STATUS_BLOCK, PVOID, ULONG, FILE_INFORMATION_CLASS);
    static auto set = reinterpret_cast<Set>(
        GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSetInformationFile"));
    if (!set)
        throw Error{ERROR_PROC_NOT_FOUND};
    DWORD bytes = static_cast<DWORD>(target.size() * sizeof(wchar_t));
    std::vector<unsigned char> data(sizeof(FILE_RENAME_INFO) + bytes);
    auto info = reinterpret_cast<FILE_RENAME_INFO *>(data.data());
    info->ReplaceIfExists = FALSE;
    info->RootDirectory = dest;
    info->FileNameLength = bytes;
    std::memcpy(info->FileName, target.data(), bytes);
    IO_STATUS_BLOCK io{};
    auto status = set(file.get(), &io, info, static_cast<ULONG>(data.size()),
                      static_cast<FILE_INFORMATION_CLASS>(10));
    if (status < 0)
        throw Error{static_cast<ULONG>(status)};
    file.reset();
    auto installed = child(dest, target, FILE_READ_ATTRIBUTES, FILE_OPEN, 0);
    auto after = identity(installed.get());
    if (before.nFileIndexHigh != after.nFileIndexHigh ||
        before.nFileIndexLow != after.nFileIndexLow)
        throw Error{ERROR_FILE_INVALID};
}
} // namespace sa::win
