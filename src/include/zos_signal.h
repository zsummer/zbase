/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_SIGNAL_H
#define ZOS_SIGNAL_H

#include <atomic>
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
#include <signal.h>
#include <unistd.h>
#endif

class zos_signal
{
public:
    enum signal_id : int
    {
        kSigHup = 1,
        kSigInt = 2,
        kSigPipe = 3,
        kSigUsr1 = 4,
        kSigSegv = 5,
        kSigAbrt = 6,
        kSigFpe = 7,
        kSigIll = 8,
        kSigBus = 9,
        kSigTerm = 10,
        kSigAlrm = 11,
        kSigSys = 12,
        kSigTrap = 13,
    };

    typedef void (*simple_handler)(int signal_id);
    typedef void (*extended_handler)(int signal_id, const void* platform_info, void* platform_context);

    static s32 set_handler(int signal_id, simple_handler handler);
    static s32 set_extended_handler(int signal_id, extended_handler handler);
    static s32 ignore(int signal_id);
    static s32 reset(int signal_id);
    static s32 raise_signal(int signal_id);
    static s32 send_signal(s64 pid, int signal_id);

private:
    enum handler_state
    {
        kStateDefault = 0,
        kStateIgnored = 1,
        kStateHandled = 2,
    };

    struct signal_slot
    {
        std::atomic<simple_handler> simple;
        std::atomic<extended_handler> extended;
        std::atomic<int> state;
        signal_slot();
    };

    struct signal_registry
    {
        signal_slot slots[kSigTrap + 1];
    };

    static signal_registry& registry();
    static bool is_valid_signal(int signal_id);
    static s32 dispatch_local(int signal_id, const void* platform_info, void* platform_context);
#if defined(_WIN32)
    static BOOL WINAPI console_ctrl_handler(DWORD ctrl_type);
    static s32 install_console_handler();
#else
    static int native_signal(int signal_id);
    static int abstract_signal(int native);
    static void linux_simple_dispatch(int native);
    static void linux_extended_dispatch(int native, siginfo_t* info, void* context);
    static s32 install_native(int signal_id, simple_handler simple, extended_handler extended, int state);
#endif
};

inline zos_signal::signal_slot::signal_slot()
{
    simple.store(nullptr);
    extended.store(nullptr);
    state.store(kStateDefault);
}

inline zos_signal::signal_registry& zos_signal::registry()
{
    static signal_registry instance;
    return instance;
}

inline bool zos_signal::is_valid_signal(int signal_id)
{
    return signal_id >= kSigHup && signal_id <= kSigTrap;
}

inline s32 zos_signal::dispatch_local(int signal_id, const void* platform_info, void* platform_context)
{
    signal_slot& slot = registry().slots[signal_id];
    simple_handler simple = slot.simple.load();
    if (simple != nullptr)
    {
        simple(signal_id);
        return zos_status::kOk;
    }
    extended_handler extended = slot.extended.load();
    if (extended != nullptr)
    {
        extended(signal_id, platform_info, platform_context);
        return zos_status::kOk;
    }
    return zos_status::kNotSupported;
}

#if defined(_WIN32)
inline BOOL WINAPI zos_signal::console_ctrl_handler(DWORD ctrl_type)
{
    int signal_id = 0;
    switch (ctrl_type)
    {
    case CTRL_C_EVENT:
    case CTRL_BREAK_EVENT:
        signal_id = kSigInt;
        break;
    case CTRL_CLOSE_EVENT:
    case CTRL_LOGOFF_EVENT:
    case CTRL_SHUTDOWN_EVENT:
        signal_id = kSigTerm;
        break;
    default:
        return FALSE;
    }
    signal_slot& slot = registry().slots[signal_id];
    int state = slot.state.load();
    if (state == kStateIgnored)
    {
        return TRUE;
    }
    if (state == kStateHandled)
    {
        dispatch_local(signal_id, nullptr, nullptr);
        return TRUE;
    }
    return FALSE;
}

inline s32 zos_signal::install_console_handler()
{
    BOOL ok = SetConsoleCtrlHandler(console_ctrl_handler, TRUE);
    if (!ok)
    {
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
}
#else
inline int zos_signal::native_signal(int signal_id)
{
    switch (signal_id)
    {
    case kSigHup:
        return SIGHUP;
    case kSigInt:
        return SIGINT;
    case kSigPipe:
        return SIGPIPE;
    case kSigUsr1:
        return SIGUSR1;
    case kSigSegv:
        return SIGSEGV;
    case kSigAbrt:
        return SIGABRT;
    case kSigFpe:
        return SIGFPE;
    case kSigIll:
        return SIGILL;
    case kSigBus:
        return SIGBUS;
    case kSigTerm:
        return SIGTERM;
    case kSigAlrm:
        return SIGALRM;
    case kSigSys:
        return SIGSYS;
    case kSigTrap:
        return SIGTRAP;
    default:
        return 0;
    }
}

inline int zos_signal::abstract_signal(int native)
{
    switch (native)
    {
    case SIGHUP:
        return kSigHup;
    case SIGINT:
        return kSigInt;
    case SIGPIPE:
        return kSigPipe;
    case SIGUSR1:
        return kSigUsr1;
    case SIGSEGV:
        return kSigSegv;
    case SIGABRT:
        return kSigAbrt;
    case SIGFPE:
        return kSigFpe;
    case SIGILL:
        return kSigIll;
    case SIGBUS:
        return kSigBus;
    case SIGTERM:
        return kSigTerm;
    case SIGALRM:
        return kSigAlrm;
    case SIGSYS:
        return kSigSys;
    case SIGTRAP:
        return kSigTrap;
    default:
        return 0;
    }
}

inline void zos_signal::linux_simple_dispatch(int native)
{
    int signal_id = abstract_signal(native);
    if (signal_id == 0)
    {
        return;
    }
    signal_slot& slot = registry().slots[signal_id];
    simple_handler handler = slot.simple.load();
    if (handler != nullptr)
    {
        handler(signal_id);
    }
}

inline void zos_signal::linux_extended_dispatch(int native, siginfo_t* info, void* context)
{
    int signal_id = abstract_signal(native);
    if (signal_id == 0)
    {
        return;
    }
    signal_slot& slot = registry().slots[signal_id];
    simple_handler simple = slot.simple.load();
    if (simple != nullptr)
    {
        simple(signal_id);
        return;
    }
    extended_handler handler = slot.extended.load();
    if (handler != nullptr)
    {
        handler(signal_id, static_cast<const void*>(info), context);
    }
}

inline s32 zos_signal::install_native(int signal_id, simple_handler simple, extended_handler extended, int state)
{
    int native = native_signal(signal_id);
    if (native == 0)
    {
        return zos_status::kInvalidArgument;
    }
    struct sigaction action;
    memset(&action, 0, sizeof(action));
    sigemptyset(&action.sa_mask);
    if (state == kStateIgnored)
    {
        action.sa_handler = SIG_IGN;
        action.sa_flags = 0;
    }
    else if (state == kStateDefault)
    {
        action.sa_handler = SIG_DFL;
        action.sa_flags = 0;
    }
    else if (simple != nullptr)
    {
        action.sa_handler = linux_simple_dispatch;
        action.sa_flags = SA_RESTART;
    }
    else
    {
        action.sa_sigaction = linux_extended_dispatch;
        action.sa_flags = SA_SIGINFO | SA_RESTART;
    }
    if (sigaction(native, &action, nullptr) != 0)
    {
        if (errno == EINVAL)
        {
            return zos_status::kInvalidArgument;
        }
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
}
#endif

inline s32 zos_signal::set_handler(int signal_id, simple_handler handler)
{
    if (!is_valid_signal(signal_id) || handler == nullptr)
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    s32 ret = install_console_handler();
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(handler);
    slot.extended.store(nullptr);
    slot.state.store(kStateHandled);
    return zos_status::kOk;
#else
    s32 ret = install_native(signal_id, handler, nullptr, kStateHandled);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.extended.store(nullptr);
    slot.simple.store(handler);
    slot.state.store(kStateHandled);
    return zos_status::kOk;
#endif
}

inline s32 zos_signal::set_extended_handler(int signal_id, extended_handler handler)
{
    if (!is_valid_signal(signal_id) || handler == nullptr)
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    s32 ret = install_console_handler();
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(handler);
    slot.state.store(kStateHandled);
    return zos_status::kOk;
#else
    s32 ret = install_native(signal_id, nullptr, handler, kStateHandled);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(handler);
    slot.state.store(kStateHandled);
    return zos_status::kOk;
#endif
}

inline s32 zos_signal::ignore(int signal_id)
{
    if (!is_valid_signal(signal_id))
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    s32 ret = install_console_handler();
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(nullptr);
    slot.state.store(kStateIgnored);
    return zos_status::kOk;
#else
    s32 ret = install_native(signal_id, nullptr, nullptr, kStateIgnored);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(nullptr);
    slot.state.store(kStateIgnored);
    return zos_status::kOk;
#endif
}

inline s32 zos_signal::reset(int signal_id)
{
    if (!is_valid_signal(signal_id))
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(nullptr);
    slot.state.store(kStateDefault);
    return zos_status::kOk;
#else
    s32 ret = install_native(signal_id, nullptr, nullptr, kStateDefault);
    if (ret != zos_status::kOk)
    {
        return ret;
    }
    signal_slot& slot = registry().slots[signal_id];
    slot.simple.store(nullptr);
    slot.extended.store(nullptr);
    slot.state.store(kStateDefault);
    return zos_status::kOk;
#endif
}

inline s32 zos_signal::raise_signal(int signal_id)
{
    if (!is_valid_signal(signal_id))
    {
        return zos_status::kInvalidArgument;
    }
    signal_slot& slot = registry().slots[signal_id];
    int state = slot.state.load();
    if (state == kStateIgnored)
    {
        return zos_status::kOk;
    }
#if defined(_WIN32)
    if (state == kStateHandled)
    {
        return dispatch_local(signal_id, nullptr, nullptr);
    }
    return zos_status::kNotSupported;
#else
    int native = native_signal(signal_id);
    if (native == 0)
    {
        return zos_status::kInvalidArgument;
    }
    if (::raise(native) != 0)
    {
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
#endif
}

inline s32 zos_signal::send_signal(s64 pid, int signal_id)
{
    if (!is_valid_signal(signal_id) || pid <= 0)
    {
        return zos_status::kInvalidArgument;
    }
#if defined(_WIN32)
    s64 current_pid = static_cast<s64>(GetCurrentProcessId());
    if (pid == current_pid)
    {
        return raise_signal(signal_id);
    }
    if (signal_id != kSigTerm && signal_id != kSigInt)
    {
        return zos_status::kNotSupported;
    }
    HANDLE process = OpenProcess(PROCESS_TERMINATE, FALSE, static_cast<DWORD>(pid));
    if (process == nullptr)
    {
        DWORD error = GetLastError();
        if (error == ERROR_INVALID_PARAMETER)
        {
            return zos_status::kNotFound;
        }
        if (error == ERROR_ACCESS_DENIED)
        {
            return zos_status::kPermissionDenied;
        }
        return zos_status::kSystemError;
    }
    BOOL terminated = TerminateProcess(process, static_cast<UINT>(128 + signal_id));
    CloseHandle(process);
    if (!terminated)
    {
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
#else
    int native = native_signal(signal_id);
    if (native == 0)
    {
        return zos_status::kInvalidArgument;
    }
    if (::kill(static_cast<pid_t>(pid), native) != 0)
    {
        int error = errno;
        if (error == ESRCH)
        {
            return zos_status::kNotFound;
        }
        if (error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        if (error == EINVAL)
        {
            return zos_status::kInvalidArgument;
        }
        return zos_status::kSystemError;
    }
    return zos_status::kOk;
#endif
}

#endif
