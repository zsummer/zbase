/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_PATH_H
#define ZOS_PATH_H

#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <string>
#include <vector>
#include "zos_status.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winioctl.h>
#ifndef IO_REPARSE_TAG_SYMLINK
#define IO_REPARSE_TAG_SYMLINK 0xA000000CL
#endif
#ifndef IO_REPARSE_TAG_MOUNT_POINT
#define IO_REPARSE_TAG_MOUNT_POINT 0xA0000003L
#endif
#ifndef FSCTL_SET_REPARSE_POINT
#define FSCTL_SET_REPARSE_POINT 0x000900A4
#endif
#ifndef FSCTL_GET_REPARSE_POINT
#define FSCTL_GET_REPARSE_POINT 0x000900A8
#endif
#else
#include <errno.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#endif
#endif

class zos_dir;

class zos_path
{
public:
    enum link_kind
    {
        kLinkSymbolic = 1,
        kLinkJunction = 2,
    };

    struct attributes
    {
        bool exists;
        bool is_file;
        bool is_directory;
        bool is_symlink;
    };

    static s32 join(const std::string& base, const std::string& child, std::string& out);
    static s32 normalize(const std::string& input, std::string& out);
    static s32 basename(const char* input, char* out, size_t out_size);
    static s32 basename(const std::string& input, std::string& out);
    static s32 dirname(const std::string& input, std::string& out);
    static s32 query(const std::string& input, attributes& out);
    static s32 exists(const std::string& input, bool& out);
    static s32 is_file(const std::string& input, bool& out);
    static s32 is_dir(const std::string& input, bool& out);
    static s32 is_symlink(const std::string& input, bool& out);
    static s32 executable_path(char* out, size_t out_size);
    static s32 executable_path(std::string& out);
    static s32 create_link(const std::string& target, const std::string& link_path, bool is_directory, link_kind& out_kind);
    static s32 read_link(const std::string& input, std::string& out);

private:
    static bool is_separator(char ch);
#if defined(_WIN32)
    static s32 map_win_error(DWORD error);
    static s32 narrow_to_wide(const std::string& text, std::wstring& out);
    static s32 wide_to_narrow(const std::wstring& text, std::string& out);
    static void replace_separators_wide(std::wstring& text);
    static s32 full_path_wide(const std::wstring& wide_input, std::wstring& out);
    static s32 full_path_wide(const std::string& input, std::wstring& out);
    static s32 api_path_wide(const std::string& input, std::wstring& out);
    static s32 read_link_target_narrow(const std::wstring& wide_target, std::string& out);
    static s32 create_junction(const std::wstring& link_api, const std::string& link_path, const std::string& target, link_kind& out_kind);
#endif
    friend class zos_dir;
};

inline bool zos_path::is_separator(char ch)
{
#if defined(_WIN32)
    return ch == '/' || ch == '\\';
#else
    return ch == '/';
#endif
}

inline s32 zos_path::join(const std::string& base, const std::string& child, std::string& out)
{
    if (base.empty())
    {
        out = child;
        return zos_status::kOk;
    }
    if (child.empty())
    {
        out = base;
        return zos_status::kOk;
    }
    if (is_separator(base[base.size() - 1]))
    {
        out = base + child;
        return zos_status::kOk;
    }
    out = base + "/" + child;
    return zos_status::kOk;
}

inline s32 zos_path::normalize(const std::string& input, std::string& out)
{
    if (input.empty())
    {
        return zos_status::kInvalidArgument;
    }

    std::vector<std::string> parts;
    std::string prefix;
    bool has_windows_drive = false;
    bool is_unc = false;
    bool is_absolute = false;

#if defined(_WIN32)
    size_t pos = 0;
    if (input.size() >= 2 && ((input[0] >= 'A' && input[0] <= 'Z') || (input[0] >= 'a' && input[0] <= 'z')) && input[1] == ':')
    {
        has_windows_drive = true;
        prefix = input.substr(0, 2);
        pos = 2;
        if (pos < input.size() && is_separator(input[pos]))
        {
            is_absolute = true;
            while (pos < input.size() && is_separator(input[pos]))
            {
                ++pos;
            }
        }
    }
    else if (input.size() >= 2 && is_separator(input[0]) && is_separator(input[1]))
    {
        is_unc = true;
        is_absolute = true;
        pos = 0;
        while (pos < input.size() && is_separator(input[pos]))
        {
            ++pos;
        }
        size_t server_begin = pos;
        while (pos < input.size() && !is_separator(input[pos]))
        {
            ++pos;
        }
        if (pos == server_begin)
        {
            return zos_status::kInvalidArgument;
        }
        std::string server = input.substr(server_begin, pos - server_begin);
        while (pos < input.size() && is_separator(input[pos]))
        {
            ++pos;
        }
        size_t share_begin = pos;
        while (pos < input.size() && !is_separator(input[pos]))
        {
            ++pos;
        }
        if (pos == share_begin)
        {
            return zos_status::kInvalidArgument;
        }
        std::string share = input.substr(share_begin, pos - share_begin);
        prefix = "//" + server + "/" + share;
    }
    else if (input[0] == '/')
    {
        is_absolute = true;
        prefix = "/";
        while (pos < input.size() && is_separator(input[pos]))
        {
            ++pos;
        }
    }
#else
    size_t pos = 0;
    if (input[0] == '/')
    {
        is_absolute = true;
        prefix = "/";
        while (pos < input.size() && input[pos] == '/')
        {
            ++pos;
        }
    }
#endif

    while (pos < input.size())
    {
        while (pos < input.size() && is_separator(input[pos]))
        {
            ++pos;
        }
        if (pos >= input.size())
        {
            break;
        }
        size_t begin = pos;
        while (pos < input.size() && !is_separator(input[pos]))
        {
            ++pos;
        }
        std::string part = input.substr(begin, pos - begin);
        if (part == ".")
        {
            continue;
        }
        if (part == "..")
        {
            if (!parts.empty() && parts.back() != "..")
            {
                parts.pop_back();
                continue;
            }
            if (is_absolute)
            {
                continue;
            }
            parts.push_back(part);
            continue;
        }
        parts.push_back(part);
    }

    out.clear();
    if (is_unc)
    {
        out = prefix;
        for (size_t index = 0; index < parts.size(); ++index)
        {
            out += "/";
            out += parts[index];
        }
        return zos_status::kOk;
    }
    if (has_windows_drive)
    {
        out = prefix;
        if (is_absolute)
        {
            out += "/";
        }
        for (size_t index = 0; index < parts.size(); ++index)
        {
            if (index > 0)
            {
                out += "/";
            }
            out += parts[index];
        }
        return zos_status::kOk;
    }
    if (is_absolute)
    {
        out = prefix;
        for (size_t index = 0; index < parts.size(); ++index)
        {
            if (index > 0)
            {
                out += "/";
            }
            out += parts[index];
        }
        return zos_status::kOk;
    }
    if (parts.empty())
    {
        out = ".";
        return zos_status::kOk;
    }
    for (size_t index = 0; index < parts.size(); ++index)
    {
        if (index > 0)
        {
            out += "/";
        }
        out += parts[index];
    }
    return zos_status::kOk;
}

inline s32 zos_path::basename(const char* input, char* out, size_t out_size)
{
    if (input == nullptr || input[0] == '\0' || out == nullptr || out_size == 0)
    {
        return zos_status::kInvalidArgument;
    }
    out[0] = '\0';
    size_t end = strlen(input);
    while (end > 0 && is_separator(input[end - 1]))
    {
        --end;
    }
    if (end == 0)
    {
        if (out_size < 2)
        {
            return zos_status::kBufferTooSmall;
        }
        out[0] = '/';
        out[1] = '\0';
        return zos_status::kOk;
    }
    size_t begin = end;
    while (begin > 0 && !is_separator(input[begin - 1]))
    {
        --begin;
    }
    size_t length = end - begin;
    if (length + 1 > out_size)
    {
        return zos_status::kBufferTooSmall;
    }
    memcpy(out, input + begin, length);
    out[length] = '\0';
    return zos_status::kOk;
}

inline s32 zos_path::basename(const std::string& input, std::string& out)
{
    std::string buffer(input.size() + 1, '\0');
    s32 ret = basename(input.c_str(), &buffer[0], buffer.size());
    if (ret == zos_status::kOk)
    {
        out = buffer.c_str();
    }
    return ret;
}

inline s32 zos_path::dirname(const std::string& input, std::string& out)
{
    if (input.empty())
    {
        return zos_status::kInvalidArgument;
    }
    size_t end = input.size();
    while (end > 0 && is_separator(input[end - 1]))
    {
        --end;
    }
    if (end == 0)
    {
        out = "/";
        return zos_status::kOk;
    }
    size_t begin = end;
    while (begin > 0 && !is_separator(input[begin - 1]))
    {
        --begin;
    }
    if (begin == 0)
    {
        out = ".";
        return zos_status::kOk;
    }
    size_t sep_index = begin - 1;
    size_t dir_end = sep_index;
    while (dir_end > 0 && is_separator(input[dir_end - 1]))
    {
        --dir_end;
    }
    if (dir_end == 0)
    {
        out = "/";
        return zos_status::kOk;
    }
    if (input[dir_end - 1] == ':')
    {
        out = input.substr(0, dir_end) + "/";
        return zos_status::kOk;
    }
    out = input.substr(0, dir_end);
    return zos_status::kOk;
}

#if defined(_WIN32)
inline s32 zos_path::map_win_error(DWORD error)
{
    if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_DIRECTORY)
    {
        return zos_status::kNotFound;
    }
    if (error == ERROR_ACCESS_DENIED || error == ERROR_PRIVILEGE_NOT_HELD)
    {
        return zos_status::kPermissionDenied;
    }
    if (error == ERROR_ALREADY_EXISTS || error == ERROR_FILE_EXISTS)
    {
        return zos_status::kAlreadyExists;
    }
    if (error == ERROR_INVALID_NAME || error == ERROR_FILENAME_EXCED_RANGE)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kSystemError;
}

inline s32 zos_path::narrow_to_wide(const std::string& text, std::wstring& out)
{
    out.clear();
    if (text.empty())
    {
        return zos_status::kOk;
    }
    int size = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0)
    {
        return zos_status::kInvalidArgument;
    }
    out.resize(static_cast<size_t>(size));
    int written = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), &out[0], size);
    if (written != size)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kOk;
}

inline s32 zos_path::wide_to_narrow(const std::wstring& text, std::string& out)
{
    out.clear();
    if (text.empty())
    {
        return zos_status::kOk;
    }
    int size = WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
    if (size <= 0)
    {
        return zos_status::kInvalidArgument;
    }
    out.resize(static_cast<size_t>(size));
    int written = WideCharToMultiByte(CP_ACP, 0, text.data(), static_cast<int>(text.size()), &out[0], size, nullptr, nullptr);
    if (written != size)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kOk;
}

inline void zos_path::replace_separators_wide(std::wstring& text)
{
    for (size_t index = 0; index < text.size(); ++index)
    {
        if (text[index] == L'/')
        {
            text[index] = L'\\';
        }
    }
}

inline s32 zos_path::full_path_wide(const std::wstring& wide_input, std::wstring& out)
{
    DWORD size = 260;
    for (;;)
    {
        out.resize(static_cast<size_t>(size));
        DWORD length = GetFullPathNameW(wide_input.c_str(), size, &out[0], nullptr);
        if (length == 0)
        {
            return map_win_error(GetLastError());
        }
        if (length < size)
        {
            out.resize(static_cast<size_t>(length));
            return zos_status::kOk;
        }
        size = length + 1;
    }
}

inline s32 zos_path::full_path_wide(const std::string& input, std::wstring& out)
{
    std::wstring wide_input;
    s32 ret = narrow_to_wide(input, wide_input);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    replace_separators_wide(wide_input);
    return full_path_wide(wide_input, out);
}

inline s32 zos_path::api_path_wide(const std::string& input, std::wstring& out)
{
    std::wstring full;
    s32 ret = full_path_wide(input, full);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    if (full.size() >= 4 && full[0] == L'\\' && full[1] == L'\\' && full[2] == L'?' && full[3] == L'\\')
    {
        out = full;
        return zos_status::kOk;
    }
    if (full.size() >= 2 && full[0] == L'\\' && full[1] == L'\\')
    {
        out = L"\\\\?\\UNC\\" + full.substr(2);
        return zos_status::kOk;
    }
    out = L"\\\\?\\" + full;
    return zos_status::kOk;
}

inline s32 zos_path::read_link_target_narrow(const std::wstring& wide_target, std::string& out)
{
    std::wstring target = wide_target;
    if (target.size() >= 7 && target.compare(0, 7, L"\\??\\UNC\\") == 0)
    {
        target = L"\\\\" + target.substr(8);
    }
    else if (target.size() >= 4 && target.compare(0, 4, L"\\??\\") == 0)
    {
        target = target.substr(4);
    }
    std::string narrow;
    s32 ret = wide_to_narrow(target, narrow);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    return normalize(narrow, out);
}
#endif

inline s32 zos_path::query(const std::string& input, attributes& out)
{
    out.exists = false;
    out.is_file = false;
    out.is_directory = false;
    out.is_symlink = false;
    if (input.empty())
    {
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    std::wstring api_path;
    s32 ret = api_path_wide(input, api_path);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    WIN32_FIND_DATAW find_data;
    HANDLE handle = FindFirstFileW(api_path.c_str(), &find_data);
    if (handle == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
        {
            return zos_status::kOk;
        }
        return map_win_error(error);
    }
    FindClose(handle);

    out.exists = true;
    DWORD own_attributes = find_data.dwFileAttributes;
    if ((own_attributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        if (find_data.dwReserved0 == IO_REPARSE_TAG_SYMLINK || find_data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT)
        {
            out.is_symlink = true;
        }
    }

    HANDLE target_handle = CreateFileW(api_path.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                       nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS, nullptr);
    if (target_handle == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
        {
            return zos_status::kOk;
        }
        return map_win_error(error);
    }
    BY_HANDLE_FILE_INFORMATION info;
    memset(&info, 0, sizeof(info));
    BOOL info_ok = GetFileInformationByHandle(target_handle, &info);
    DWORD info_error = GetLastError();
    CloseHandle(target_handle);
    if (!info_ok)
    {
        return map_win_error(info_error);
    }
    if ((info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
    {
        out.is_directory = true;
    }
    else
    {
        out.is_file = true;
    }
    return zos_status::kOk;
#else
    struct stat link_stat;
    if (lstat(input.c_str(), &link_stat) != 0)
    {
        int error = errno;
        if (error == ENOENT || error == ENOTDIR)
        {
            return zos_status::kOk;
        }
        if (error == EACCES || error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        if (error == ENAMETOOLONG)
        {
            return zos_status::kInvalidArgument;
        }
        return zos_status::kSystemError;
    }
    out.exists = true;
    out.is_symlink = S_ISLNK(link_stat.st_mode);
    struct stat target_stat;
    if (stat(input.c_str(), &target_stat) != 0)
    {
        int error = errno;
        if (error == ENOENT || error == ENOTDIR)
        {
            return zos_status::kOk;
        }
        if (error == EACCES || error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        return zos_status::kSystemError;
    }
    if (S_ISDIR(target_stat.st_mode))
    {
        out.is_directory = true;
    }
    else if (S_ISREG(target_stat.st_mode))
    {
        out.is_file = true;
    }
    return zos_status::kOk;
#endif
}

inline s32 zos_path::exists(const std::string& input, bool& out)
{
    attributes info;
    s32 ret = query(input, info);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    out = info.exists;
    return zos_status::kOk;
}

inline s32 zos_path::is_file(const std::string& input, bool& out)
{
    attributes info;
    s32 ret = query(input, info);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    out = info.is_file;
    return zos_status::kOk;
}

inline s32 zos_path::is_dir(const std::string& input, bool& out)
{
    attributes info;
    s32 ret = query(input, info);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    out = info.is_directory;
    return zos_status::kOk;
}

inline s32 zos_path::is_symlink(const std::string& input, bool& out)
{
    attributes info;
    s32 ret = query(input, info);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    out = info.is_symlink;
    return zos_status::kOk;
}

inline s32 zos_path::executable_path(char* out, size_t out_size)
{
    if (out == nullptr || out_size == 0)
    {
        return zos_status::kInvalidArgument;
    }
    out[0] = '\0';
#if defined(_WIN32)
    char buffer[4096];
    DWORD length = GetModuleFileNameA(nullptr, buffer, static_cast<DWORD>(sizeof(buffer)));
    if (length == 0)
    {
        return map_win_error(GetLastError());
    }
    if (length >= sizeof(buffer))
    {
        return zos_status::kSystemError;
    }
    if (static_cast<size_t>(length) + 1 > out_size)
    {
        return zos_status::kBufferTooSmall;
    }
    memcpy(out, buffer, static_cast<size_t>(length) + 1);
    for (DWORD index = 0; index < length; ++index)
    {
        if (out[index] == '\\')
        {
            out[index] = '/';
        }
    }
    return zos_status::kOk;
#elif defined(__APPLE__)
    char buffer[4096];
    uint32_t actual_size = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &actual_size) != 0)
    {
        return zos_status::kSystemError;
    }
    size_t length = strlen(buffer);
    if (length + 1 > out_size)
    {
        return zos_status::kBufferTooSmall;
    }
    memcpy(out, buffer, length + 1);
    return zos_status::kOk;
#else
    ssize_t length = readlink("/proc/self/exe", out, out_size);
    if (length < 0)
    {
        int error = errno;
        if (error == EACCES || error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        return zos_status::kSystemError;
    }
    if (static_cast<size_t>(length) >= out_size)
    {
        out[0] = '\0';
        return zos_status::kBufferTooSmall;
    }
    out[length] = '\0';
    return zos_status::kOk;
#endif
}

inline s32 zos_path::executable_path(std::string& out)
{
    char buffer[512];
    s32 ret = executable_path(buffer, sizeof(buffer));
    if (ret == zos_status::kOk)
    {
        out = buffer;
        return ret;
    }
    if (ret != zos_status::kBufferTooSmall)
    {
        return ret;
    }
    size_t size = 1024;
    for (;;)
    {
        std::string large(size, '\0');
        ret = executable_path(&large[0], large.size());
        if (ret != zos_status::kBufferTooSmall)
        {
            if (ret == zos_status::kOk)
            {
                out = large.c_str();
            }
            return ret;
        }
        size *= 2;
    }
}

#if defined(_WIN32)
inline s32 zos_path::create_junction(const std::wstring& link_api, const std::string& link_path, const std::string& target, link_kind& out_kind)
{
    if (!CreateDirectoryW(link_api.c_str(), nullptr))
    {
        DWORD error = GetLastError();
        if (error == ERROR_ALREADY_EXISTS)
        {
            return zos_status::kAlreadyExists;
        }
        return map_win_error(error);
    }

    bool target_is_absolute = false;
    if (target.size() >= 2 && ((target[0] >= 'A' && target[0] <= 'Z') || (target[0] >= 'a' && target[0] <= 'z')) && target[1] == ':')
    {
        target_is_absolute = true;
    }
    if (!target.empty() && (target[0] == '/' || target[0] == '\\'))
    {
        target_is_absolute = true;
    }
    std::wstring target_full;
    s32 ret = zos_status::kOk;
    if (target_is_absolute)
    {
        ret = full_path_wide(target, target_full);
    }
    else
    {
        std::wstring link_full;
        ret = full_path_wide(link_path, link_full);
        if (ret == zos_status::kOk)
        {
            std::wstring target_wide;
            ret = narrow_to_wide(target, target_wide);
            if (ret == zos_status::kOk)
            {
                replace_separators_wide(target_wide);
                size_t separator = link_full.find_last_of(L"\\/");
                std::wstring combined;
                if (separator == std::wstring::npos)
                {
                    combined = target_wide;
                }
                else
                {
                    combined = link_full.substr(0, separator + 1) + target_wide;
                }
                ret = full_path_wide(combined, target_full);
            }
        }
    }
    if (ret != zos_status::kOk)
    {
        RemoveDirectoryW(link_api.c_str());
        return ret;
    }

    DWORD target_attributes = GetFileAttributesW(target_full.c_str());
    if (target_attributes == INVALID_FILE_ATTRIBUTES)
    {
        DWORD error = GetLastError();
        RemoveDirectoryW(link_api.c_str());
        return map_win_error(error);
    }
    if ((target_attributes & FILE_ATTRIBUTE_DIRECTORY) == 0)
    {
        RemoveDirectoryW(link_api.c_str());
        return zos_status::kNotFound;
    }

    HANDLE handle = CreateFileW(link_api.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING,
                                FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        RemoveDirectoryW(link_api.c_str());
        return map_win_error(error);
    }

    std::wstring substitute = L"\\??\\" + target_full;
    std::wstring print_name = target_full;
    size_t substitute_bytes = substitute.size() * sizeof(wchar_t);
    size_t print_bytes = print_name.size() * sizeof(wchar_t);
    size_t path_buffer_bytes = substitute_bytes + sizeof(wchar_t) + print_bytes + sizeof(wchar_t);
    size_t data_length = 8 + path_buffer_bytes;
    std::vector<unsigned char> buffer(8 + data_length, 0);
    ULONG reparse_tag = IO_REPARSE_TAG_MOUNT_POINT;
    USHORT data_len = static_cast<USHORT>(data_length);
    USHORT reserved = 0;
    USHORT substitute_offset = 0;
    USHORT substitute_length = static_cast<USHORT>(substitute_bytes);
    USHORT print_offset = static_cast<USHORT>(substitute_bytes + sizeof(wchar_t));
    USHORT print_length = static_cast<USHORT>(print_bytes);
    memcpy(&buffer[0], &reparse_tag, sizeof(reparse_tag));
    memcpy(&buffer[4], &data_len, sizeof(data_len));
    memcpy(&buffer[6], &reserved, sizeof(reserved));
    memcpy(&buffer[8], &substitute_offset, sizeof(substitute_offset));
    memcpy(&buffer[10], &substitute_length, sizeof(substitute_length));
    memcpy(&buffer[12], &print_offset, sizeof(print_offset));
    memcpy(&buffer[14], &print_length, sizeof(print_length));
    memcpy(&buffer[16], substitute.data(), substitute_bytes);
    memcpy(&buffer[16 + substitute_bytes + sizeof(wchar_t)], print_name.data(), print_bytes);

    DWORD returned = 0;
    BOOL io_ok = DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT, &buffer[0], static_cast<DWORD>(buffer.size()),
                                 nullptr, 0, &returned, nullptr);
    DWORD io_error = GetLastError();
    CloseHandle(handle);
    if (!io_ok)
    {
        RemoveDirectoryW(link_api.c_str());
        return map_win_error(io_error);
    }
    out_kind = kLinkJunction;
    return zos_status::kOk;
}
#endif

inline s32 zos_path::create_link(const std::string& target, const std::string& link_path, bool is_directory, link_kind& out_kind)
{
    if (target.empty() || link_path.empty())
    {
        return zos_status::kInvalidArgument;
    }
    attributes link_info;
    s32 ret = query(link_path, link_info);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    if (link_info.exists)
    {
        return zos_status::kAlreadyExists;
    }

#if defined(_WIN32)
    std::wstring link_api;
    ret = api_path_wide(link_path, link_api);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    std::wstring target_wide;
    ret = narrow_to_wide(target, target_wide);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    replace_separators_wide(target_wide);
    DWORD flags = 0;
#if defined(SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE)
    flags |= SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE;
#else
    flags |= 0x2;
#endif
    if (is_directory)
    {
        flags |= SYMBOLIC_LINK_FLAG_DIRECTORY;
    }
    if (CreateSymbolicLinkW(link_api.c_str(), target_wide.c_str(), flags))
    {
        out_kind = kLinkSymbolic;
        return zos_status::kOk;
    }
    DWORD symlink_error = GetLastError();
    if (is_directory)
    {
        s32 fallback = create_junction(link_api, link_path, target, out_kind);
        if (fallback == zos_status::kOk)
        {
            return zos_status::kOk;
        }
        if (fallback == zos_status::kAlreadyExists)
        {
            return fallback;
        }
        if (symlink_error == ERROR_ACCESS_DENIED || symlink_error == ERROR_PRIVILEGE_NOT_HELD ||
            symlink_error == ERROR_NOT_SUPPORTED || symlink_error == ERROR_INVALID_FUNCTION)
        {
            return fallback;
        }
    }
    return map_win_error(symlink_error);
#else
    if (symlink(target.c_str(), link_path.c_str()) != 0)
    {
        int error = errno;
        if (error == EEXIST)
        {
            return zos_status::kAlreadyExists;
        }
        if (error == ENOENT || error == ENOTDIR)
        {
            return zos_status::kNotFound;
        }
        if (error == EACCES || error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        if (error == ENAMETOOLONG)
        {
            return zos_status::kInvalidArgument;
        }
        return zos_status::kSystemError;
    }
    out_kind = kLinkSymbolic;
    return zos_status::kOk;
#endif
}

inline s32 zos_path::read_link(const std::string& input, std::string& out)
{
    if (input.empty())
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    std::wstring api_path;
    s32 ret = api_path_wide(input, api_path);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    HANDLE handle = CreateFileW(api_path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
    if (handle == INVALID_HANDLE_VALUE)
    {
        return map_win_error(GetLastError());
    }
    std::vector<unsigned char> buffer(16384, 0);
    DWORD returned = 0;
    BOOL io_ok = DeviceIoControl(handle, FSCTL_GET_REPARSE_POINT, nullptr, 0, &buffer[0],
                                 static_cast<DWORD>(buffer.size()), &returned, nullptr);
    DWORD io_error = GetLastError();
    CloseHandle(handle);
    if (!io_ok)
    {
        if (io_error == ERROR_NOT_A_REPARSE_POINT)
        {
            return zos_status::kInvalidArgument;
        }
        return map_win_error(io_error);
    }
    if (returned < 8)
    {
        return zos_status::kSystemError;
    }
    ULONG reparse_tag = 0;
    memcpy(&reparse_tag, &buffer[0], sizeof(reparse_tag));
    size_t data_offset = 0;
    if (reparse_tag == IO_REPARSE_TAG_SYMLINK)
    {
        data_offset = 20;
    }
    else if (reparse_tag == IO_REPARSE_TAG_MOUNT_POINT)
    {
        data_offset = 16;
    }
    else
    {
        return zos_status::kInvalidArgument;
    }
    if (returned < data_offset + 4)
    {
        return zos_status::kSystemError;
    }
    USHORT substitute_offset = 0;
    USHORT substitute_length = 0;
    USHORT print_offset = 0;
    USHORT print_length = 0;
    memcpy(&substitute_offset, &buffer[8], sizeof(substitute_offset));
    memcpy(&substitute_length, &buffer[10], sizeof(substitute_length));
    memcpy(&print_offset, &buffer[12], sizeof(print_offset));
    memcpy(&print_length, &buffer[14], sizeof(print_length));
    size_t chosen_offset = substitute_offset;
    size_t chosen_length = substitute_length;
    if (chosen_length == 0)
    {
        chosen_offset = print_offset;
        chosen_length = print_length;
    }
    size_t path_start = data_offset + chosen_offset;
    if (path_start + chosen_length > returned || (chosen_length % 2) != 0)
    {
        return zos_status::kSystemError;
    }
    std::wstring wide_target;
    wide_target.resize(chosen_length / 2);
    if (chosen_length > 0)
    {
        memcpy(&wide_target[0], &buffer[path_start], chosen_length);
    }
    return read_link_target_narrow(wide_target, out);
#else
    size_t size = 256;
    std::vector<char> buffer;
    for (;;)
    {
        buffer.resize(size);
        ssize_t length = readlink(input.c_str(), &buffer[0], buffer.size());
        if (length < 0)
        {
            int error = errno;
            if (error == EINVAL)
            {
                return zos_status::kInvalidArgument;
            }
            if (error == ENOENT || error == ENOTDIR)
            {
                return zos_status::kNotFound;
            }
            if (error == EACCES || error == EPERM)
            {
                return zos_status::kPermissionDenied;
            }
            return zos_status::kSystemError;
        }
        if (static_cast<size_t>(length) < buffer.size())
        {
            std::string target(buffer.begin(), buffer.begin() + length);
            return normalize(target, out);
        }
        if (size > 1024 * 1024)
        {
            return zos_status::kSystemError;
        }
        size = size * 2;
    }
#endif
}

#endif
