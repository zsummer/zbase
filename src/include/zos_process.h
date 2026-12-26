/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#pragma once
#ifndef ZOS_PROCESS_H
#define ZOS_PROCESS_H

#include <string>
#include <string.h>
#include <vector>
#include "zformatter.h"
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
#include <fcntl.h>
#include <unistd.h>
#include <sys/wait.h>
#endif

class zos_process
{
public:
    static s32 run_capture(const char* const* args, char* output, size_t output_size, s32& exit_code);
    static s32 run_capture(const char* const* args, std::string& output, s32& exit_code);
    static s32 run_capture(const std::vector<std::string>& args, std::string& output, s32& exit_code);
private:
    static s32 run_capture_impl(const char* const* args, zformatter& output, s32& exit_code);
#if defined(_WIN32)
    static s32 map_win_error(DWORD error);
    static s32 append_quoted_arg(const wchar_t* arg, size_t arg_length,
                                 wchar_t* command, size_t& command_length, size_t command_size);
#endif
};

#if defined(_WIN32)
inline s32 zos_process::map_win_error(DWORD error)
{
    if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND || error == ERROR_DIRECTORY)
    {
        return zos_status::kNotFound;
    }
    if (error == ERROR_ACCESS_DENIED)
    {
        return zos_status::kPermissionDenied;
    }
    return zos_status::kSystemError;
}

inline s32 zos_process::append_quoted_arg(const wchar_t* arg, size_t arg_length,
                                          wchar_t* command, size_t& command_length, size_t command_size)
{
    if (command_length + 1 >= command_size)
    {
        return zos_status::kBufferTooSmall;
    }
    if (arg_length == 0)
    {
        if (command_length + 3 > command_size)
        {
            return zos_status::kBufferTooSmall;
        }
        command[command_length++] = L'"';
        command[command_length++] = L'"';
        command[command_length] = L'\0';
        return zos_status::kOk;
    }

    bool need_quote = false;
    for (size_t index = 0; index < arg_length; ++index)
    {
        wchar_t ch = arg[index];
        if (ch == L' ' || ch == L'\t' || ch == L'"')
        {
            need_quote = true;
            break;
        }
    }
    if (!need_quote)
    {
        if (command_length + arg_length + 1 > command_size)
        {
            return zos_status::kBufferTooSmall;
        }
        memcpy(command + command_length, arg, arg_length * sizeof(wchar_t));
        command_length += arg_length;
        command[command_length] = L'\0';
        return zos_status::kOk;
    }

    if (command_length + 2 > command_size)
    {
        return zos_status::kBufferTooSmall;
    }
    command[command_length++] = L'"';
    size_t backslashes = 0;
    for (size_t index = 0; index < arg_length; ++index)
    {
        wchar_t ch = arg[index];
        if (ch == L'\\')
        {
            ++backslashes;
            continue;
        }
        if (ch == L'"')
        {
            size_t append_count = backslashes * 2 + 1;
            if (command_length + append_count + 2 > command_size)
            {
                return zos_status::kBufferTooSmall;
            }
            for (size_t i = 0; i < append_count; ++i)
            {
                command[command_length++] = L'\\';
            }
            command[command_length++] = L'"';
            backslashes = 0;
            continue;
        }
        if (backslashes > 0)
        {
            if (command_length + backslashes + 1 > command_size)
            {
                return zos_status::kBufferTooSmall;
            }
            for (size_t i = 0; i < backslashes; ++i)
            {
                command[command_length++] = L'\\';
            }
            backslashes = 0;
        }
        if (command_length + 1 >= command_size)
        {
            return zos_status::kBufferTooSmall;
        }
        command[command_length++] = ch;
    }
    if (backslashes > 0)
    {
        size_t append_count = backslashes * 2;
        if (command_length + append_count + 2 > command_size)
        {
            return zos_status::kBufferTooSmall;
        }
        for (size_t i = 0; i < append_count; ++i)
        {
            command[command_length++] = L'\\';
        }
    }
    if (command_length + 2 > command_size)
    {
        return zos_status::kBufferTooSmall;
    }
    command[command_length++] = L'"';
    command[command_length] = L'\0';
    return zos_status::kOk;
}
#endif

inline s32 zos_process::run_capture_impl(const char* const* args, zformatter& output, s32& exit_code)
{
    if (args == nullptr || args[0] == nullptr || args[0][0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    const size_t kCommandLineSize = 32768;
    wchar_t command_line[kCommandLineSize];
    command_line[0] = L'\0';
    size_t command_length = 0;
    for (size_t index = 0; args[index] != nullptr; ++index)
    {
        if (index > 0)
        {
            if (command_length + 2 >= kCommandLineSize)
            {
                return zos_status::kBufferTooSmall;
            }
            command_line[command_length++] = L' ';
            command_line[command_length] = L'\0';
        }
        const size_t arg_bytes = strlen(args[index]);
        if (arg_bytes == 0)
        {
            s32 ret = append_quoted_arg(nullptr, 0, command_line, command_length, kCommandLineSize);
            if (ret != zos_status::kOk)
            {
                return ret;
            }
            continue;
        }
        if (arg_bytes > static_cast<size_t>(0x7fffffff))
        {
            return zos_status::kInvalidArgument;
        }
        wchar_t wide_arg[kCommandLineSize];
        int wide_length = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, args[index],
                                              static_cast<int>(arg_bytes), wide_arg, static_cast<int>(kCommandLineSize));
        if (wide_length <= 0)
        {
            DWORD error = GetLastError();
            if (error == ERROR_INSUFFICIENT_BUFFER)
            {
                return zos_status::kBufferTooSmall;
            }
            return zos_status::kInvalidArgument;
        }
        s32 ret = append_quoted_arg(wide_arg, static_cast<size_t>(wide_length),
                                    command_line, command_length, kCommandLineSize);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
    }
    if (command_length == 0)
    {
        return zos_status::kInvalidArgument;
    }

    SECURITY_ATTRIBUTES security;
    memset(&security, 0, sizeof(security));
    security.nLength = sizeof(security);
    security.bInheritHandle = TRUE;

    HANDLE read_handle = nullptr;
    HANDLE write_handle = nullptr;
    BOOL pipe_ok = CreatePipe(&read_handle, &write_handle, &security, 0);
    if (!pipe_ok)
    {
        return zos_status::kSystemError;
    }
    if (!SetHandleInformation(read_handle, HANDLE_FLAG_INHERIT, 0))
    {
        CloseHandle(read_handle);
        CloseHandle(write_handle);
        return zos_status::kSystemError;
    }

    STARTUPINFOW startup;
    memset(&startup, 0, sizeof(startup));
    startup.cb = sizeof(startup);
    startup.dwFlags = STARTF_USESTDHANDLES;
    startup.hStdInput = GetStdHandle(STD_INPUT_HANDLE);
    startup.hStdError = GetStdHandle(STD_ERROR_HANDLE);
    startup.hStdOutput = write_handle;

    PROCESS_INFORMATION process_info;
    memset(&process_info, 0, sizeof(process_info));
    BOOL started = CreateProcessW(nullptr, command_line, nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process_info);
    DWORD start_error = GetLastError();
    CloseHandle(write_handle);
    if (!started)
    {
        CloseHandle(read_handle);
        return map_win_error(start_error);
    }

    char buffer[4096];
    DWORD read_error = 0;
    for (;;)
    {
        DWORD bytes_read = 0;
        BOOL read_ok = ReadFile(read_handle, buffer, static_cast<DWORD>(sizeof(buffer)), &bytes_read, nullptr);
        if (!read_ok)
        {
            read_error = GetLastError();
            break;
        }
        if (bytes_read == 0)
        {
            break;
        }
        (void)output.write_block(buffer, static_cast<size_t>(bytes_read));
    }
    CloseHandle(read_handle);

    DWORD wait_result = WaitForSingleObject(process_info.hProcess, INFINITE);
    DWORD process_exit_code = 0;
    BOOL exit_ok = FALSE;
    if (wait_result == WAIT_OBJECT_0)
    {
        exit_ok = GetExitCodeProcess(process_info.hProcess, &process_exit_code);
    }
    CloseHandle(process_info.hThread);
    CloseHandle(process_info.hProcess);

    if (read_error != 0 && read_error != ERROR_BROKEN_PIPE)
    {
        return map_win_error(read_error);
    }
    if (wait_result != WAIT_OBJECT_0 || !exit_ok)
    {
        return zos_status::kSystemError;
    }

    exit_code = static_cast<s32>(process_exit_code);
    return zos_status::kOk;
#else
    int out_pipe[2] = { -1, -1 };
    int err_pipe[2] = { -1, -1 };
    if (pipe(out_pipe) != 0)
    {
        return zos_status::kSystemError;
    }
    if (pipe(err_pipe) != 0)
    {
        close(out_pipe[0]);
        close(out_pipe[1]);
        return zos_status::kSystemError;
    }
    fcntl(err_pipe[1], F_SETFD, FD_CLOEXEC);

    pid_t child = fork();
    if (child < 0)
    {
        close(out_pipe[0]);
        close(out_pipe[1]);
        close(err_pipe[0]);
        close(err_pipe[1]);
        return zos_status::kSystemError;
    }
    if (child == 0)
    {
        close(out_pipe[0]);
        close(err_pipe[0]);
        if (dup2(out_pipe[1], STDOUT_FILENO) < 0)
        {
            int error_value = errno;
            (void)write(err_pipe[1], &error_value, sizeof(error_value));
            _exit(127);
        }
        close(out_pipe[1]);
        execvp(args[0], const_cast<char* const*>(args));
        int error_value = errno;
        (void)write(err_pipe[1], &error_value, sizeof(error_value));
        _exit(127);
    }

    close(out_pipe[1]);
    close(err_pipe[1]);

    char buffer[4096];
    for (;;)
    {
        ssize_t bytes_read = read(out_pipe[0], buffer, sizeof(buffer));
        if (bytes_read > 0)
        {
            (void)output.write_block(buffer, static_cast<size_t>(bytes_read));
            continue;
        }
        if (bytes_read == 0)
        {
            break;
        }
        if (errno == EINTR)
        {
            continue;
        }
        close(out_pipe[0]);
        close(err_pipe[0]);
        waitpid(child, nullptr, 0);
        return zos_status::kSystemError;
    }
    close(out_pipe[0]);

    int exec_error = 0;
    ssize_t error_bytes = read(err_pipe[0], &exec_error, sizeof(exec_error));
    close(err_pipe[0]);

    int status = 0;
    for (;;)
    {
        pid_t wait_pid = waitpid(child, &status, 0);
        if (wait_pid == child)
        {
            break;
        }
        if (wait_pid < 0 && errno == EINTR)
        {
            continue;
        }
        return zos_status::kSystemError;
    }
    if (error_bytes > 0)
    {
        if (exec_error == ENOENT)
        {
            return zos_status::kNotFound;
        }
        if (exec_error == EACCES || exec_error == EPERM)
        {
            return zos_status::kPermissionDenied;
        }
        return zos_status::kSystemError;
    }

    s32 code = 0;
    if (WIFEXITED(status))
    {
        code = static_cast<s32>(WEXITSTATUS(status));
    }
    else if (WIFSIGNALED(status))
    {
        code = 128 + static_cast<s32>(WTERMSIG(status));
    }
    exit_code = code;
    return zos_status::kOk;
#endif
}

inline s32 zos_process::run_capture(const char* const* args, char* output, size_t output_size, s32& exit_code)
{
    if (output == nullptr || output_size == 0)
    {
        return zos_status::kInvalidArgument;
    }
    if (args == nullptr || args[0] == nullptr || args[0][0] == '\0')
    {
        return zos_status::kInvalidArgument;
    }
    zformatter formatter(output, output_size);
    return run_capture_impl(args, formatter, exit_code);
}

inline s32 zos_process::run_capture(const char* const* args, std::string& output, s32& exit_code)
{
    zformatter_static<4096> formatter;
    s32 ret = run_capture_impl(args, formatter, exit_code);
    if (ret == zos_status::kOk)
    {
        output.assign(formatter.data(), formatter.size());
    }
    return ret;
}

inline s32 zos_process::run_capture(const std::vector<std::string>& args, std::string& output, s32& exit_code)
{
    if (args.empty() || args[0].empty())
    {
        return zos_status::kInvalidArgument;
    }
    const size_t kStackArgCount = 16;
    const char* stack_args[kStackArgCount];
    std::vector<const char*> heap_args;
    const char** raw_args = stack_args;
    if (args.size() + 1 > kStackArgCount)
    {
        heap_args.reserve(args.size() + 1);
        for (size_t index = 0; index < args.size(); ++index)
        {
            heap_args.push_back(args[index].c_str());
        }
        heap_args.push_back(nullptr);
        raw_args = &heap_args[0];
    }
    else
    {
        for (size_t index = 0; index < args.size(); ++index)
        {
            stack_args[index] = args[index].c_str();
        }
        stack_args[args.size()] = nullptr;
    }
    return run_capture(raw_args, output, exit_code);
}

#endif
