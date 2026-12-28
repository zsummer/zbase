/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_SYMBOL_H
#define ZOS_SYMBOL_H

#include <string>
#include "zos_status.h"

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <mutex>
#else
#include <cstdlib>
#include <cstring>
#include <cxxabi.h>
#endif

class zos_symbol
{
public:
    static s32 demangle(const char* name, char* out, size_t out_size);
    static s32 demangle(const char* name, std::string& out);

    // 规整编译器 typeid(T).name() 得到的类型名 去掉 Itanium 的长度前缀并反名字化 MSVC 的类型名去掉 class/struct 等前缀
    // 失败时尽量退回原始文本 返回值的含义和 demangle 相同
    static s32 normalize_type_name(const char* name, char* out, size_t out_size);
    static s32 normalize_type_name(const char* name, std::string& out);
#if defined(_WIN32)
private:
    typedef DWORD (WINAPI* undecorate_function)(PCSTR, PSTR, DWORD, DWORD);

    struct demangle_api
    {
        HMODULE module;
        undecorate_function undecorate;
        std::mutex lock;
        demangle_api();
        ~demangle_api();
        s32 load();
    };

    static demangle_api& api();
#endif
};

#if defined(_WIN32)
inline zos_symbol::demangle_api::demangle_api()
{
    module = nullptr;
    undecorate = nullptr;
}

inline zos_symbol::demangle_api::~demangle_api()
{
    if (module != nullptr)
    {
        FreeLibrary(module);
    }
}

inline s32 zos_symbol::demangle_api::load()
{
    if (undecorate != nullptr)
    {
        return zos_status::kOk;
    }
    module = LoadLibraryW(L"dbghelp.dll");
    if (module == nullptr)
    {
        return zos_status::kNotSupported;
    }
    undecorate = reinterpret_cast<undecorate_function>(GetProcAddress(module, "UnDecorateSymbolName"));
    if (undecorate == nullptr)
    {
        FreeLibrary(module);
        module = nullptr;
        return zos_status::kNotSupported;
    }
    return zos_status::kOk;
}

inline zos_symbol::demangle_api& zos_symbol::api()
{
    static demangle_api instance;
    return instance;
}
#endif

inline s32 zos_symbol::demangle(const char* name, char* out, size_t out_size)
{
    if (out == nullptr || out_size == 0)
    {
        return zos_status::kInvalidArgument;
    }
    out[0] = '\0';
    if (name == nullptr || name[0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    if (name[0] != '?')
    {
        size_t length = strlen(name);
        if (length >= out_size)
        {
            return zos_status::kBufferTooSmall;
        }
        memcpy(out, name, length + 1);
        return zos_status::kOk;
    }
    demangle_api& demangler = api();
    std::lock_guard<std::mutex> guard(demangler.lock);
    s32 ret = demangler.load();
    if (ret != zos_status::kOk)
    {
        size_t length = strlen(name);
        if (length >= out_size)
        {
            return zos_status::kBufferTooSmall;
        }
        memcpy(out, name, length + 1);
        return ret;
    }
    DWORD length = demangler.undecorate(name, out, static_cast<DWORD>(out_size), 0);
    if (length == 0)
    {
        size_t name_length = strlen(name);
        if (name_length >= out_size)
        {
            out[0] = '\0';
            return zos_status::kBufferTooSmall;
        }
        memcpy(out, name, name_length + 1);
        return zos_status::kNotSupported;
    }
    return zos_status::kOk;
#else
    if (!(name[0] == '_' && name[1] == 'Z'))
    {
        size_t length = strlen(name);
        if (length >= out_size)
        {
            return zos_status::kBufferTooSmall;
        }
        memcpy(out, name, length + 1);
        return zos_status::kOk;
    }
    int status = 0;
    size_t demangled_size = out_size;
    char* demangled = abi::__cxa_demangle(name, out, &demangled_size, &status);
    if (status == 0 && demangled != nullptr)
    {
        if (demangled != out)
        {
            size_t length = strlen(demangled);
            if (length >= out_size)
            {
                free(demangled);
                out[0] = '\0';
                return zos_status::kBufferTooSmall;
            }
            memcpy(out, demangled, length + 1);
            free(demangled);
        }
        return zos_status::kOk;
    }
    if (demangled != nullptr && demangled != out)
    {
        free(demangled);
    }
    if (status == -1)
    {
        out[0] = '\0';
        return zos_status::kBufferTooSmall;
    }
    size_t length = strlen(name);
    if (length >= out_size)
    {
        return zos_status::kBufferTooSmall;
    }
    memcpy(out, name, length + 1);
    if (status == -1)
    {
        return zos_status::kSystemError;
    }
    if (status == -2)
    {
        return zos_status::kNotSupported;
    }
    if (status == -3)
    {
        out[0] = '\0';
        return zos_status::kInvalidArgument;
    }
    return zos_status::kNotSupported;
#endif
}

inline s32 zos_symbol::demangle(const char* name, std::string& out)
{
    char buffer[4096];
    s32 ret = demangle(name, buffer, sizeof(buffer));
    if (ret != zos_status::kBufferTooSmall)
    {
        out = buffer;
        return ret;
    }

    std::string large(8192, '\0');
    for (;;)
    {
        ret = demangle(name, &large[0], large.size());
        if (ret != zos_status::kBufferTooSmall)
        {
            out = large.c_str();
            return ret;
        }
        large.resize(large.size() * 2);
    }
}


inline s32 zos_symbol::normalize_type_name(const char* name, char* out, size_t out_size)
{
    if (out == nullptr || out_size == 0)
    {
        return zos_status::kInvalidArgument;
    }
    out[0] = '\0';
    if (name == nullptr || name[0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    s32 ret = demangle(name, out, out_size);
    if (ret == zos_status::kBufferTooSmall)
    {
        return ret;
    }
    // MSVC 对类型名会带 class/struct/union/enum 前缀
    bool stripped = true;
    while (stripped)
    {
        stripped = false;
        static const char* const kPrefixes[] = { "class ", "struct ", "union ", "enum ", "const ", "volatile " };
        for (const char* prefix : kPrefixes)
        {
            const size_t prefix_len = strlen(prefix);
            if (strncmp(out, prefix, prefix_len) == 0)
            {
                memmove(out, out + prefix_len, strlen(out + prefix_len) + 1);
                stripped = true;
                break;
            }
        }
    }
    return zos_status::kOk;
#else
    // Itanium ABI 的 typeinfo 名是类型编码 有的带 _Z 前缀 有的是 19Class 这样的长度前缀
    // __cxa_demangle 直接接受类型编码 先尝试它 失败再按长度前缀退回
    int status = 0;
    size_t demangled_size = out_size;
    char* demangled = abi::__cxa_demangle(name, out, &demangled_size, &status);
    if (status == 0 && demangled != nullptr)
    {
        if (demangled != out)
        {
            const size_t length = strlen(demangled);
            if (length >= out_size)
            {
                free(demangled);
                out[0] = '\0';
                return zos_status::kBufferTooSmall;
            }
            memcpy(out, demangled, length + 1);
            free(demangled);
        }
        return zos_status::kOk;
    }
    if (demangled != nullptr && demangled != out)
    {
        free(demangled);
    }
    if (status == -1)
    {
        out[0] = '\0';
        return zos_status::kBufferTooSmall;
    }

    const char* p = name;
    size_t length = 0;
    while (*p >= '0' && *p <= '9')
    {
        length = length * 10 + static_cast<size_t>(*p - '0');
        ++p;
    }
    if (length > 0 && strlen(p) == length)
    {
        if (length >= out_size)
        {
            return zos_status::kBufferTooSmall;
        }
        memcpy(out, p, length);
        out[length] = '\0';
        return zos_status::kOk;
    }
    const size_t raw_length = strlen(name);
    if (raw_length >= out_size)
    {
        return zos_status::kBufferTooSmall;
    }
    memcpy(out, name, raw_length + 1);
    return zos_status::kOk;
#endif
}

inline s32 zos_symbol::normalize_type_name(const char* name, std::string& out)
{
    char buffer[512];
    s32 ret = normalize_type_name(name, buffer, sizeof(buffer));
    if (ret != zos_status::kBufferTooSmall)
    {
        out = buffer;
        return ret;
    }

    std::string large(1024, '\0');
    for (;;)
    {
        ret = normalize_type_name(name, &large[0], large.size());
        if (ret != zos_status::kBufferTooSmall)
        {
            out = large.c_str();
            return ret;
        }
        large.resize(large.size() * 2);
    }
}

#endif
