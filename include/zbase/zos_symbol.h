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
    static s32 demangle(const char* name, std::string& out);
    static s32 demangle(const std::string& name, std::string& out);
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

inline s32 zos_symbol::demangle(const char* name, std::string& out)
{
    if (name == nullptr || name[0] == '\0')
    {
        out.clear();
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    if (name[0] != '?')
    {
        out = name;
        return zos_status::kOk;
    }
    demangle_api& demangler = api();
    std::lock_guard<std::mutex> guard(demangler.lock);
    s32 ret = demangler.load();
    if (ret != zos_status::kOk)
    {
        out = name;
        return ret;
    }
    char buffer[4096];
    DWORD length = demangler.undecorate(name, buffer, static_cast<DWORD>(sizeof(buffer)), 0);
    if (length == 0)
    {
        out = name;
        return zos_status::kNotSupported;
    }
    out.assign(buffer, static_cast<size_t>(length));
    return zos_status::kOk;
#else
    int status = 0;
    char* demangled = abi::__cxa_demangle(name, nullptr, nullptr, &status);
    if (status == 0 && demangled != nullptr)
    {
        out = demangled;
        free(demangled);
        return zos_status::kOk;
    }
    free(demangled);
    out = name;
    if (status == -1)
    {
        return zos_status::kSystemError;
    }
    if (status == -2)
    {
        if (name[0] == '_' && name[1] == 'Z')
        {
            return zos_status::kNotSupported;
        }
        return zos_status::kOk;
    }
    if (status == -3)
    {
        out.clear();
        return zos_status::kInvalidArgument;
    }
    return zos_status::kNotSupported;
#endif
}

inline s32 zos_symbol::demangle(const std::string& name, std::string& out)
{
    return demangle(name.c_str(), out);
}

#endif
