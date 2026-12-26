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
    static s32 run_capture(const std::vector<std::string>& args, std::string& output, s32& exit_code);
#if defined(_WIN32)
private:
    static s32 map_win_error(DWORD error);
    static s32 narrow_to_wide(const std::string& text, std::wstring& out);
    static s32 append_quoted_arg(const std::wstring& arg, std::wstring& command);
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

inline s32 zos_process::narrow_to_wide(const std::string& text, std::wstring& out)
{
    out.clear();
    if (text.empty())
    {
        return zos_status::kOk;
    }
    int size = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0);
    if (size <= 0)
    {
        return zos_status::kInvalidArgument;
    }
    out.resize(static_cast<size_t>(size));
    int written = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), &out[0], size);
    if (written != size)
    {
        return zos_status::kInvalidArgument;
    }
    return zos_status::kOk;
}

inline s32 zos_process::append_quoted_arg(const std::wstring& arg, std::wstring& command)
{
    if (arg.empty())
    {
        command += L"\"\"";
        return zos_status::kOk;
    }
    bool need_quote = false;
    for (size_t index = 0; index < arg.size(); ++index)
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
        command += arg;
        return zos_status::kOk;
    }
    command += L'"';
    size_t backslashes = 0;
    for (size_t index = 0; index < arg.size(); ++index)
    {
        wchar_t ch = arg[index];
        if (ch == L'\\')
        {
            ++backslashes;
            continue;
        }
        if (ch == L'"')
        {
            command.append(backslashes * 2 + 1, L'\\');
            command += L'"';
            backslashes = 0;
            continue;
        }
        if (backslashes > 0)
        {
            command.append(backslashes, L'\\');
            backslashes = 0;
        }
        command += ch;
    }
    if (backslashes > 0)
    {
        command.append(backslashes * 2, L'\\');
    }
    command += L'"';
    return zos_status::kOk;
}
#endif

inline s32 zos_process::run_capture(const std::vector<std::string>& args, std::string& output, s32& exit_code)
{
    if (args.empty())
    {
        return zos_status::kInvalidArgument;
    }
    if (args[0].empty())
    {
        return zos_status::kInvalidArgument;
    }

#if defined(_WIN32)
    std::vector<std::wstring> wide_args;
    wide_args.reserve(args.size());
    for (size_t index = 0; index < args.size(); ++index)
    {
        std::wstring wide_arg;
        s32 ret = narrow_to_wide(args[index], wide_arg);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
        wide_args.push_back(wide_arg);
    }

    std::wstring command_line;
    for (size_t index = 0; index < wide_args.size(); ++index)
    {
        if (index > 0)
        {
            command_line += L' ';
        }
        s32 ret = append_quoted_arg(wide_args[index], command_line);
        if (ret != zos_status::kOk)
        {
            return ret;
        }
    }
    std::vector<wchar_t> command_buffer(command_line.begin(), command_line.end());
    command_buffer.push_back(L'\0');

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
    BOOL started = CreateProcessW(nullptr, &command_buffer[0], nullptr, nullptr, TRUE, 0, nullptr, nullptr, &startup, &process_info);
    DWORD start_error = GetLastError();
    CloseHandle(write_handle);
    if (!started)
    {
        CloseHandle(read_handle);
        return map_win_error(start_error);
    }

    std::string captured;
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
        captured.append(buffer, static_cast<size_t>(bytes_read));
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

    output = captured;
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
        std::vector<char*> argv;
        argv.reserve(args.size() + 1);
        for (size_t index = 0; index < args.size(); ++index)
        {
            argv.push_back(const_cast<char*>(args[index].c_str()));
        }
        argv.push_back(nullptr);
        execvp(argv[0], &argv[0]);
        int error_value = errno;
        (void)write(err_pipe[1], &error_value, sizeof(error_value));
        _exit(127);
    }

    close(out_pipe[1]);
    close(err_pipe[1]);

    std::string captured;
    char buffer[4096];
    for (;;)
    {
        ssize_t bytes_read = read(out_pipe[0], buffer, sizeof(buffer));
        if (bytes_read > 0)
        {
            captured.append(buffer, static_cast<size_t>(bytes_read));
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
    output = captured;
    exit_code = code;
    return zos_status::kOk;
#endif
}

#endif
