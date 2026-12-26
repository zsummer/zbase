/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_TEST_COMMON_H
#define ZOS_TEST_COMMON_H

#include <fstream>
#include <stdio.h>
#include <string>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#endif

inline std::string zos_test_temp_name(const std::string& prefix)
{
#if defined(_WIN32)
    unsigned long pid = static_cast<unsigned long>(GetCurrentProcessId());
#else
    unsigned long pid = static_cast<unsigned long>(getpid());
#endif
    char buffer[64];
    snprintf(buffer, sizeof(buffer), "_%lu", pid);
    return prefix + buffer;
}

inline bool zos_test_create_dir(const std::string& path)
{
#if defined(_WIN32)
    return CreateDirectoryA(path.c_str(), nullptr) != 0;
#else
    return mkdir(path.c_str(), 0755) == 0;
#endif
}

inline bool zos_test_write_file(const std::string& path, const std::string& content)
{
    std::ofstream stream(path.c_str(), std::ios::out | std::ios::binary | std::ios::trunc);
    if (!stream.is_open())
    {
        return false;
    }
    stream.write(content.data(), static_cast<std::streamsize>(content.size()));
    bool ok = stream.good();
    stream.close();
    return ok;
}

inline bool zos_test_remove_file(const std::string& path)
{
#if defined(_WIN32)
    return DeleteFileA(path.c_str()) != 0;
#else
    return unlink(path.c_str()) == 0;
#endif
}

inline bool zos_test_remove_dir(const std::string& path)
{
#if defined(_WIN32)
    return RemoveDirectoryA(path.c_str()) != 0;
#else
    return rmdir(path.c_str()) == 0;
#endif
}

inline bool zos_test_remove_link(const std::string& path)
{
#if defined(_WIN32)
    DWORD attributes = GetFileAttributesA(path.c_str());
    if (attributes != INVALID_FILE_ATTRIBUTES && (attributes & FILE_ATTRIBUTE_DIRECTORY) != 0)
    {
        return RemoveDirectoryA(path.c_str()) != 0;
    }
    return DeleteFileA(path.c_str()) != 0;
#else
    return unlink(path.c_str()) == 0;
#endif
}

#endif
