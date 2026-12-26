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

#endif
