/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_COMPILER_H
#define ZOS_COMPILER_H

#include "zos_status.h"

#if defined(_MSC_VER)
#include <intrin.h>
#endif

class zos_compiler
{
public:
    static bool likely(bool value);
    static bool unlikely(bool value);
    static u32 clz32(u32 value);
    static u32 ctz32(u32 value);
    static u32 ffs32(u32 value);
    static u32 clz64(u64 value);
    static u32 ctz64(u64 value);
    static u32 ffs64(u64 value);
};

inline bool zos_compiler::likely(bool value)
{
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_expect(!!(value), 1) != 0;
#else
    return value;
#endif
}

inline bool zos_compiler::unlikely(bool value)
{
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_expect(!!(value), 0) != 0;
#else
    return value;
#endif
}

inline u32 zos_compiler::clz32(u32 value)
{
    if (value == 0)
    {
        return 32;
    }
#if defined(__GNUC__) || defined(__clang__)
    return static_cast<u32>(__builtin_clz(value));
#elif defined(_MSC_VER)
    unsigned long index = 0;
    _BitScanReverse(&index, value);
    return 31 - static_cast<u32>(index);
#else
    u32 count = 0;
    while ((value & 0x80000000u) == 0)
    {
        ++count;
        value <<= 1;
    }
    return count;
#endif
}

inline u32 zos_compiler::ctz32(u32 value)
{
    if (value == 0)
    {
        return 32;
    }
#if defined(__GNUC__) || defined(__clang__)
    return static_cast<u32>(__builtin_ctz(value));
#elif defined(_MSC_VER)
    unsigned long index = 0;
    _BitScanForward(&index, value);
    return static_cast<u32>(index);
#else
    u32 count = 0;
    while ((value & 1u) == 0)
    {
        ++count;
        value >>= 1;
    }
    return count;
#endif
}

inline u32 zos_compiler::ffs32(u32 value)
{
    if (value == 0)
    {
        return 0;
    }
    return ctz32(value) + 1;
}

inline u32 zos_compiler::clz64(u64 value)
{
    if (value == 0)
    {
        return 64;
    }
#if defined(__GNUC__) || defined(__clang__)
    return static_cast<u32>(__builtin_clzll(value));
#elif defined(_MSC_VER)
    unsigned long index = 0;
    _BitScanReverse64(&index, value);
    return 63 - static_cast<u32>(index);
#else
    u32 count = 0;
    while ((value & 0x8000000000000000ull) == 0)
    {
        ++count;
        value <<= 1;
    }
    return count;
#endif
}

inline u32 zos_compiler::ctz64(u64 value)
{
    if (value == 0)
    {
        return 64;
    }
#if defined(__GNUC__) || defined(__clang__)
    return static_cast<u32>(__builtin_ctzll(value));
#elif defined(_MSC_VER)
    unsigned long index = 0;
    _BitScanForward64(&index, value);
    return static_cast<u32>(index);
#else
    u32 count = 0;
    while ((value & 1ull) == 0)
    {
        ++count;
        value >>= 1;
    }
    return count;
#endif
}

inline u32 zos_compiler::ffs64(u64 value)
{
    if (value == 0)
    {
        return 0;
    }
    return ctz64(value) + 1;
}

#endif
