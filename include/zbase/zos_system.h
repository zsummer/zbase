/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_SYSTEM_H
#define ZOS_SYSTEM_H

#include <stddef.h>
#include <string.h>
#include "zos_status.h"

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
#include <time.h>
#include <unistd.h>
#include <sys/mman.h>
#endif

class zos_system
{
public:
    static s32 cpu_count(u32& out);
    static s32 page_size(u64& out);
    static s32 process_id(s64& out);
    static s32 sleep_us(u64 usec);
    static s32 sleep_ms(u32 msec);
    static s32 discard_pages(void* addr, size_t size);
};

inline s32 zos_system::cpu_count(u32& out)
{
#if defined(_WIN32)
    SYSTEM_INFO info;
    memset(&info, 0, sizeof(info));
    GetSystemInfo(&info);
    if (info.dwNumberOfProcessors == 0)
    {
        out = 1;
    }
    else
    {
        out = static_cast<u32>(info.dwNumberOfProcessors);
    }
    return zos_status::kOk;
#else
    long count = sysconf(_SC_NPROCESSORS_ONLN);
    if (count <= 0)
    {
        out = 1;
    }
    else
    {
        out = static_cast<u32>(count);
    }
    return zos_status::kOk;
#endif
}

inline s32 zos_system::page_size(u64& out)
{
#if defined(_WIN32)
    SYSTEM_INFO info;
    memset(&info, 0, sizeof(info));
    GetSystemInfo(&info);
    if (info.dwPageSize == 0)
    {
        return zos_status::kSystemError;
    }
    out = static_cast<u64>(info.dwPageSize);
    return zos_status::kOk;
#else
    long size = sysconf(_SC_PAGESIZE);
    if (size <= 0)
    {
        return zos_status::kSystemError;
    }
    out = static_cast<u64>(size);
    return zos_status::kOk;
#endif
}

inline s32 zos_system::process_id(s64& out)
{
#if defined(_WIN32)
    out = static_cast<s64>(GetCurrentProcessId());
    return zos_status::kOk;
#else
    pid_t pid = getpid();
    if (pid < 0)
    {
        return zos_status::kSystemError;
    }
    out = static_cast<s64>(pid);
    return zos_status::kOk;
#endif
}

inline s32 zos_system::sleep_us(u64 usec)
{
#if defined(_WIN32)
    if (usec == 0)
    {
        return zos_status::kOk;
    }
    u64 msec = (usec + 999ull) / 1000ull;
    if (msec > 0xFFFFFFFFull)
    {
        msec = 0xFFFFFFFFull;
    }
    Sleep(static_cast<DWORD>(msec));
    return zos_status::kOk;
#else
    struct timespec req;
    req.tv_sec = static_cast<time_t>(usec / 1000000ull);
    req.tv_nsec = static_cast<long>((usec % 1000000ull) * 1000ull);
    struct timespec rem;
    while (nanosleep(&req, &rem) != 0)
    {
        if (errno != EINTR)
        {
            return zos_status::kSystemError;
        }
        req = rem;
    }
    return zos_status::kOk;
#endif
}

inline s32 zos_system::sleep_ms(u32 msec)
{
    return sleep_us(static_cast<u64>(msec) * 1000ull);
}

inline s32 zos_system::discard_pages(void* addr, size_t size)
{
    if (size == 0)
    {
        return zos_status::kOk;
    }
    if (addr == nullptr)
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    u64 page = 0;
    s32 ret = page_size(page);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    if ((reinterpret_cast<uintptr_t>(addr) & static_cast<uintptr_t>(page - 1)) != 0)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kOk;
#else
    u64 page = 0;
    s32 ret = page_size(page);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    if ((reinterpret_cast<uintptr_t>(addr) & static_cast<uintptr_t>(page - 1)) != 0)
    {
        return zos_status::kInvalidArgument;
    }
    if (madvise(addr, size, MADV_DONTNEED) != 0)
    {
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
#endif
}

#endif
