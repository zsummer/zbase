/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_DIR_H
#define ZOS_DIR_H

#include <algorithm>
#include <string>
#include <vector>
#include "zos_status.h"
#include "zos_path.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <errno.h>
#include <dirent.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

class zos_dir
{
public:
    enum entry_type
    {
        kEntryFile = 1,
        kEntryDirectory = 2,
        kEntrySymlink = 3,
        kEntryOther = 4,
    };

    struct directory_entry
    {
        std::string name;
        std::string path;
        entry_type type;
    };

    typedef bool (*visit_callback)(const directory_entry& entry, void* context);

    static s32 list(const std::string& directory, std::vector<directory_entry>& entries);
    static s32 list_by_extension(const std::string& directory, const std::string& extension, std::vector<directory_entry>& entries);
    static s32 walk(const std::string& directory, bool recursive, bool follow_links,
                    const std::string& extension, visit_callback callback, void* context);
    static s32 glob(const std::string& pattern, std::vector<std::string>& paths);
    static s32 match(const std::string& pattern, const std::string& text, bool pathname,
                     bool case_insensitive, bool& matched);

private:
    static int compare_bytes(const std::string& left, const std::string& right);
    static bool path_less(const std::string& left, const std::string& right);
    static bool entry_less(const directory_entry& left, const directory_entry& right);
    static bool ends_with(const std::string& text, const std::string& suffix);
    static s32 walk_impl(const std::string& directory, bool recursive, bool follow_links,
                         const std::string& extension, visit_callback callback, void* context);
    static char canonical_char(char ch);
    static bool is_separator_char(char ch);
    static char fold_char(char ch, bool case_insensitive);
    static bool pattern_is_valid(const std::string& pattern);
    static bool class_matches(const std::string& pattern, size_t begin, size_t end,
                              char text_ch, bool case_insensitive);
    static s32 glob_impl(const std::vector<std::string>& components, size_t index,
                         const std::string& current_path, std::vector<std::string>& results);
#if defined(_WIN32)
    static entry_type classify_win_entry(const WIN32_FIND_DATAW& data);
#endif
};

inline int zos_dir::compare_bytes(const std::string& left, const std::string& right)
{
    size_t length = left.size() < right.size() ? left.size() : right.size();
    for (size_t index = 0; index < length; ++index)
    {
        unsigned char left_ch = static_cast<unsigned char>(left[index]);
        unsigned char right_ch = static_cast<unsigned char>(right[index]);
        if (left_ch < right_ch)
        {
            return -1;
        }
        if (left_ch > right_ch)
        {
            return 1;
        }
    }
    if (left.size() < right.size())
    {
        return -1;
    }
    if (left.size() > right.size())
    {
        return 1;
    }
    return 0;
}

inline bool zos_dir::path_less(const std::string& left, const std::string& right)
{
    return compare_bytes(left, right) < 0;
}

inline bool zos_dir::entry_less(const directory_entry& left, const directory_entry& right)
{
    int name_cmp = compare_bytes(left.name, right.name);
    if (name_cmp != 0)
    {
        return name_cmp < 0;
    }
    return compare_bytes(left.path, right.path) < 0;
}

inline bool zos_dir::ends_with(const std::string& text, const std::string& suffix)
{
    if (suffix.empty())
    {
        return true;
    }
    if (text.size() < suffix.size())
    {
        return false;
    }
    return text.compare(text.size() - suffix.size(), suffix.size(), suffix) == 0;
}

#if defined(_WIN32)
inline zos_dir::entry_type zos_dir::classify_win_entry(const WIN32_FIND_DATAW& data)
{
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
    {
        if (data.dwReserved0 == IO_REPARSE_TAG_SYMLINK || data.dwReserved0 == IO_REPARSE_TAG_MOUNT_POINT)
        {
            return kEntrySymlink;
        }
    }
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
    {
        return kEntryDirectory;
    }
    if ((data.dwFileAttributes & FILE_ATTRIBUTE_DEVICE) != 0)
    {
        return kEntryOther;
    }
    return kEntryFile;
}
#endif

inline s32 zos_dir::list(const std::string& directory, std::vector<directory_entry>& entries)
{
    entries.clear();
    if (directory.empty())
    {
        return zos_status::kInvalidArgument;
    }
    std::string normalized;
    s32 ret = zos_path::normalize(directory, normalized);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    std::vector<directory_entry> collected;

#if defined(_WIN32)
    std::wstring api_directory;
    ret = zos_path::api_path_wide(normalized, api_directory);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    std::wstring search = api_directory;
    if (search.empty() || search[search.size() - 1] != L'\\')
    {
        search += L'\\';
    }
    search += L'*';
    WIN32_FIND_DATAW find_data;
    HANDLE handle = FindFirstFileW(search.c_str(), &find_data);
    if (handle == INVALID_HANDLE_VALUE)
    {
        DWORD error = GetLastError();
        if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
        {
            return zos_status::kNotFound;
        }
        return zos_path::map_win_error(error);
    }
    for (;;)
    {
        const wchar_t* name_wide = find_data.cFileName;
        if (wcscmp(name_wide, L".") != 0 && wcscmp(name_wide, L"..") != 0)
        {
            std::wstring name_wide_string(name_wide);
            std::string name;
            ret = zos_path::wide_to_narrow(name_wide_string, name);
            if (ret != zos_status::kOk)
            {
                FindClose(handle);
                return ret;
            }
            directory_entry entry;
            entry.name = name;
            zos_path::join(normalized, name, entry.path);
            entry.type = classify_win_entry(find_data);
            collected.push_back(entry);
        }
        if (!FindNextFileW(handle, &find_data))
        {
            DWORD error = GetLastError();
            if (error != ERROR_NO_MORE_FILES)
            {
                FindClose(handle);
                return zos_path::map_win_error(error);
            }
            break;
        }
    }
    FindClose(handle);
#else
    DIR* handle = opendir(normalized.c_str());
    if (handle == nullptr)
    {
        int error = errno;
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
    for (;;)
    {
        errno = 0;
        struct dirent* item = readdir(handle);
        if (item == nullptr)
        {
            if (errno != 0)
            {
                int error = errno;
                closedir(handle);
                if (error == EACCES || error == EPERM)
                {
                    return zos_status::kPermissionDenied;
                }
                return zos_status::kSystemError;
            }
            break;
        }
        if (strcmp(item->d_name, ".") == 0 || strcmp(item->d_name, "..") == 0)
        {
            continue;
        }
        directory_entry entry;
        entry.name = item->d_name;
        zos_path::join(normalized, entry.name, entry.path);
        struct stat link_stat;
        if (lstat(entry.path.c_str(), &link_stat) != 0)
        {
            int error = errno;
            closedir(handle);
            if (error == EACCES || error == EPERM)
            {
                return zos_status::kPermissionDenied;
            }
            if (error == ENOENT)
            {
                return zos_status::kNotFound;
            }
            return zos_status::kSystemError;
        }
        if (S_ISLNK(link_stat.st_mode))
        {
            entry.type = kEntrySymlink;
        }
        else if (S_ISDIR(link_stat.st_mode))
        {
            entry.type = kEntryDirectory;
        }
        else if (S_ISREG(link_stat.st_mode))
        {
            entry.type = kEntryFile;
        }
        else
        {
            entry.type = kEntryOther;
        }
        collected.push_back(entry);
    }
    closedir(handle);
#endif

    std::sort(collected.begin(), collected.end(), entry_less);
    entries.swap(collected);
    return zos_status::kOk;
}

inline s32 zos_dir::list_by_extension(const std::string& directory, const std::string& extension, std::vector<directory_entry>& entries)
{
    std::vector<directory_entry> all;
    s32 ret = list(directory, all);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    entries.clear();
    for (size_t index = 0; index < all.size(); ++index)
    {
        if (all[index].type == kEntryDirectory)
        {
            continue;
        }
        if (ends_with(all[index].name, extension))
        {
            entries.push_back(all[index]);
        }
    }
    return zos_status::kOk;
}

inline s32 zos_dir::walk_impl(const std::string& directory, bool recursive, bool follow_links,
                              const std::string& extension, visit_callback callback, void* context)
{
    std::vector<directory_entry> entries;
    s32 ret = list(directory, entries);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    for (size_t index = 0; index < entries.size(); ++index)
    {
        const directory_entry& entry = entries[index];
        if (entry.type == kEntryDirectory)
        {
            if (recursive)
            {
                ret = walk_impl(entry.path, recursive, follow_links, extension, callback, context);
                if (ret != zos_status::kOk)
                {
                    return ret;
                }
            }
            continue;
        }
        bool should_report = ends_with(entry.name, extension);
        if (should_report)
        {
            bool keep_going = callback(entry, context);
            if (!keep_going)
            {
                return zos_status::kOk;
            }
        }
        if (entry.type == kEntrySymlink && recursive && follow_links)
        {
            bool is_directory = false;
            ret = zos_path::is_dir(entry.path, is_directory);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
            if (is_directory)
            {
                ret = walk_impl(entry.path, recursive, follow_links, extension, callback, context);
                if (ret != zos_status::kOk)
                {
                    return ret;
                }
            }
        }
    }
    return zos_status::kOk;
}

inline s32 zos_dir::walk(const std::string& directory, bool recursive, bool follow_links,
                         const std::string& extension, visit_callback callback, void* context)
{
    if (directory.empty() || callback == nullptr)
    {
        return zos_status::kInvalidArgument;
    }
    std::string normalized;
    s32 ret = zos_path::normalize(directory, normalized);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    return walk_impl(normalized, recursive, follow_links, extension, callback, context);
}

inline char zos_dir::canonical_char(char ch)
{
#if defined(_WIN32)
    if (ch == '\\')
    {
        return '/';
    }
#else
    (void)ch;
#endif
    return ch;
}

inline bool zos_dir::is_separator_char(char ch)
{
    char canonical = canonical_char(ch);
    return canonical == '/';
}

inline char zos_dir::fold_char(char ch, bool case_insensitive)
{
    if (!case_insensitive)
    {
        return ch;
    }
    if (ch >= 'A' && ch <= 'Z')
    {
        return static_cast<char>(ch - 'A' + 'a');
    }
    return ch;
}

inline bool zos_dir::pattern_is_valid(const std::string& pattern)
{
    size_t index = 0;
    while (index < pattern.size())
    {
        char ch = pattern[index];
        if (ch != '[')
        {
            ++index;
            continue;
        }
        size_t cursor = index + 1;
        if (cursor < pattern.size() && (pattern[cursor] == '!' || pattern[cursor] == '^'))
        {
            ++cursor;
        }
        if (cursor < pattern.size() && pattern[cursor] == ']')
        {
            ++cursor;
        }
        bool closed = false;
        while (cursor < pattern.size())
        {
            if (pattern[cursor] == ']')
            {
                closed = true;
                break;
            }
            ++cursor;
        }
        if (!closed)
        {
            return false;
        }
        index = cursor + 1;
    }
    return true;
}

inline bool zos_dir::class_matches(const std::string& pattern, size_t begin, size_t end,
                                   char text_ch, bool case_insensitive)
{
    bool negate = false;
    size_t cursor = begin;
    if (cursor < end && (pattern[cursor] == '!' || pattern[cursor] == '^'))
    {
        negate = true;
        ++cursor;
    }
    char target = fold_char(canonical_char(text_ch), case_insensitive);
    bool matched = false;
    while (cursor < end)
    {
        char first = pattern[cursor];
        if (cursor + 2 < end && pattern[cursor + 1] == '-')
        {
            char range_begin = fold_char(canonical_char(first), case_insensitive);
            char range_end = fold_char(canonical_char(pattern[cursor + 2]), case_insensitive);
            if (target >= range_begin && target <= range_end)
            {
                matched = true;
            }
            cursor += 3;
            continue;
        }
        char literal = fold_char(canonical_char(first), case_insensitive);
        if (target == literal)
        {
            matched = true;
        }
        ++cursor;
    }
    if (negate)
    {
        return !matched;
    }
    return matched;
}

inline s32 zos_dir::match(const std::string& pattern, const std::string& text, bool pathname,
                          bool case_insensitive, bool& matched)
{
    matched = false;
    if (!pattern_is_valid(pattern))
    {
        return zos_status::kInvalidArgument;
    }
    size_t pattern_pos = 0;
    size_t text_pos = 0;
    size_t star_pattern_pos = static_cast<size_t>(-1);
    size_t star_text_pos = 0;

    while (text_pos < text.size())
    {
        char text_ch = text[text_pos];
        bool text_is_separator = is_separator_char(text_ch);
        bool token_matched = false;
        size_t next_pattern_pos = pattern_pos;
        if (pattern_pos < pattern.size())
        {
            char pattern_ch = pattern[pattern_pos];
            if (pattern_ch == '*')
            {
                star_pattern_pos = pattern_pos;
                star_text_pos = text_pos;
                ++pattern_pos;
                continue;
            }
            if (pattern_ch == '?')
            {
                if (!pathname || !text_is_separator)
                {
                    token_matched = true;
                }
                next_pattern_pos = pattern_pos + 1;
            }
            else if (pattern_ch == '[')
            {
                size_t close = pattern_pos + 1;
                while (close < pattern.size() && pattern[close] != ']')
                {
                    ++close;
                }
                if (pathname && text_is_separator)
                {
                    token_matched = false;
                }
                else
                {
                    token_matched = class_matches(pattern, pattern_pos + 1, close, text_ch, case_insensitive);
                }
                next_pattern_pos = close + 1;
            }
            else
            {
                char canonical_pattern = canonical_char(pattern_ch);
                char canonical_text = canonical_char(text_ch);
                if (canonical_pattern == canonical_text ||
                    (case_insensitive && fold_char(canonical_pattern, true) == fold_char(canonical_text, true)))
                {
                    token_matched = true;
                }
                next_pattern_pos = pattern_pos + 1;
            }
        }

        if (token_matched)
        {
            pattern_pos = next_pattern_pos;
            ++text_pos;
            continue;
        }
        if (star_pattern_pos != static_cast<size_t>(-1))
        {
            if (pathname && is_separator_char(text[star_text_pos]))
            {
                matched = false;
                return zos_status::kOk;
            }
            ++star_text_pos;
            text_pos = star_text_pos;
            pattern_pos = star_pattern_pos + 1;
            continue;
        }
        matched = false;
        return zos_status::kOk;
    }

    while (pattern_pos < pattern.size() && pattern[pattern_pos] == '*')
    {
        ++pattern_pos;
    }
    matched = pattern_pos == pattern.size();
    return zos_status::kOk;
}

inline s32 zos_dir::glob_impl(const std::vector<std::string>& components, size_t index,
                              const std::string& current_path, std::vector<std::string>& results)
{
    if (index == components.size())
    {
        if (!current_path.empty())
        {
            zos_path::attributes info;
            s32 ret = zos_path::query(current_path, info);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
            if (info.exists)
            {
                results.push_back(current_path);
            }
        }
        return zos_status::kOk;
    }

    const std::string& component = components[index];
    bool has_meta = component.find_first_of("*?[") != std::string::npos;
    bool is_last = index + 1 == components.size();

    if (!has_meta)
    {
        std::string candidate;
        if (current_path.empty())
        {
            candidate = component;
        }
        else
        {
            zos_path::join(current_path, component, candidate);
        }
        if (is_last)
        {
            zos_path::attributes info;
            s32 ret = zos_path::query(candidate, info);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
            if (info.exists)
            {
                results.push_back(candidate);
            }
            return zos_status::kOk;
        }
        zos_path::attributes info;
        s32 ret = zos_path::query(candidate, info);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        if (!info.exists)
        {
            return zos_status::kNotFound;
        }
        if (!info.is_directory)
        {
            return zos_status::kNotFound;
        }
        return glob_impl(components, index + 1, candidate, results);
    }

    std::string listing_directory = current_path.empty() ? std::string(".") : current_path;
    std::vector<directory_entry> entries;
    s32 ret = list(listing_directory, entries);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    for (size_t entry_index = 0; entry_index < entries.size(); ++entry_index)
    {
        const directory_entry& entry = entries[entry_index];
        bool name_matched = false;
        ret = match(component, entry.name, true, false, name_matched);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        if (!name_matched)
        {
            continue;
        }
        std::string candidate;
        if (current_path.empty())
        {
            candidate = entry.name;
        }
        else
        {
            zos_path::join(current_path, entry.name, candidate);
        }
        if (is_last)
        {
            results.push_back(candidate);
            continue;
        }
        bool entry_is_directory = false;
        if (entry.type == kEntryDirectory)
        {
            entry_is_directory = true;
        }
        else if (entry.type == kEntrySymlink)
        {
            ret = zos_path::is_dir(entry.path, entry_is_directory);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
        }
        if (!entry_is_directory)
        {
            continue;
        }
        ret = glob_impl(components, index + 1, candidate, results);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
    }
    return zos_status::kOk;
}

inline s32 zos_dir::glob(const std::string& pattern, std::vector<std::string>& paths)
{
    paths.clear();
    if (pattern.empty())
    {
        return zos_status::kInvalidArgument;
    }
    std::string work = pattern;
#if defined(_WIN32)
    for (size_t index = 0; index < work.size(); ++index)
    {
        if (work[index] == '\\')
        {
            work[index] = '/';
        }
    }
#endif

    std::string current_path;
    size_t pos = 0;
#if defined(_WIN32)
    if (work.size() >= 2 && ((work[0] >= 'A' && work[0] <= 'Z') || (work[0] >= 'a' && work[0] <= 'z')) && work[1] == ':')
    {
        if (work.size() >= 3 && work[2] == '/')
        {
            current_path = work.substr(0, 2) + "/";
            pos = 3;
            while (pos < work.size() && work[pos] == '/')
            {
                ++pos;
            }
        }
        else
        {
            current_path = work.substr(0, 2);
            pos = 2;
        }
    }
    else if (work.size() >= 2 && work[0] == '/' && work[1] == '/')
    {
        pos = 0;
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
        size_t server_begin = pos;
        while (pos < work.size() && work[pos] != '/')
        {
            ++pos;
        }
        if (pos == server_begin)
        {
            return zos_status::kInvalidArgument;
        }
        std::string server = work.substr(server_begin, pos - server_begin);
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
        size_t share_begin = pos;
        while (pos < work.size() && work[pos] != '/')
        {
            ++pos;
        }
        if (pos == share_begin)
        {
            return zos_status::kInvalidArgument;
        }
        std::string share = work.substr(share_begin, pos - share_begin);
        current_path = "//" + server + "/" + share;
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
    }
    else if (work[0] == '/')
    {
        current_path = "/";
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
    }
#else
    if (work[0] == '/')
    {
        current_path = "/";
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
    }
#endif

    std::vector<std::string> components;
    while (pos < work.size())
    {
        while (pos < work.size() && work[pos] == '/')
        {
            ++pos;
        }
        if (pos >= work.size())
        {
            break;
        }
        size_t begin = pos;
        while (pos < work.size() && work[pos] != '/')
        {
            ++pos;
        }
        std::string component = work.substr(begin, pos - begin);
        if (!pattern_is_valid(component))
        {
            return zos_status::kInvalidArgument;
        }
        components.push_back(component);
    }

    std::vector<std::string> collected;
    s32 ret = glob_impl(components, 0, current_path, collected);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    std::sort(collected.begin(), collected.end(), path_less);
    paths.swap(collected);
    return zos_status::kOk;
}

#endif
