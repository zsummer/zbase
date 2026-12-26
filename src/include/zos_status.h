/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_STATUS_H
#define ZOS_STATUS_H

#include <stdint.h>

#if !defined(ZBASE_USE_OUTSIDE_TYPE) && !defined(ZBASE_USE_AHEAD_TYPE) && !defined(ZBASE_USE_DEFAULT_TYPE)
#define ZBASE_USE_DEFAULT_TYPE
#endif

#ifdef ZBASE_USE_AHEAD_TYPE
using s8 = int8_t;
using u8 = uint8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using s64 = int64_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;
#endif

#ifdef ZBASE_USE_DEFAULT_TYPE
using s8 = char;
using u8 = unsigned char;
using s16 = short int;
using u16 = unsigned short int;
using s32 = int;
using u32 = unsigned int;
using s64 = long long;
using u64 = unsigned long long;
using f32 = float;
using f64 = double;
#endif

class zos_status
{
public:
    enum error_code : s32
    {
        kOk = 0,
        kInvalidArgument = -1,
        kNotSupported = -2,
        kNotFound = -3,
        kPermissionDenied = -4,
        kAlreadyExists = -5,
        kBufferTooSmall = -6,
        kIoError = -7,
        kSystemError = -8,
    };

    static bool is_ok(s32 code)
    {
        return code == kOk;
    }

    static const char* error_string(s32 code);
};

inline const char* zos_status::error_string(s32 code)
{
    switch (code)
    {
    case kOk:
        return "ok";
    case kInvalidArgument:
        return "invalid argument";
    case kNotSupported:
        return "not supported";
    case kNotFound:
        return "not found";
    case kPermissionDenied:
        return "permission denied";
    case kAlreadyExists:
        return "already exists";
    case kBufferTooSmall:
        return "buffer too small";
    case kIoError:
        return "io error";
    case kSystemError:
        return "system error";
    default:
        return "unknown error";
    }
}

#endif
