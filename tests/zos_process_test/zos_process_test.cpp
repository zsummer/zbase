/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>
#include "test_common.h"
#include "zos_process.h"
#include "zos_path.h"

s32 test_process_errors()
{
    std::vector<std::string> args;
    std::string output = "unchanged";
    s32 exit_code = 123;
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kInvalidArgument);
    ASSERT_TEST(output == "unchanged");
    ASSERT_TEST(exit_code == 123);

    args.push_back("");
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kInvalidArgument);

    args.clear();
    args.push_back("zos_not_exist_executable_12345");
    s32 ret = zos_process::run_capture(args, output, exit_code);
    ASSERT_TEST(ret == zos_status::kNotFound);
    ASSERT_TEST(output == "unchanged");

    const char* empty_args[] = { "", nullptr };
    char buffer[16] = "unchanged";
    ASSERT_TEST(zos_process::run_capture(empty_args, buffer, sizeof(buffer), exit_code) == zos_status::kInvalidArgument);
    ASSERT_TEST(strcmp(buffer, "unchanged") == 0);
    return 0;
}

s32 test_process_capture()
{
    std::string executable;
    ASSERT_TEST(zos_path::executable_path(executable) == zos_status::kOk);
    ASSERT_TEST(!executable.empty());

    std::vector<std::string> args;
    args.push_back(executable);
    args.push_back("--print-echo");
    std::string output;
    s32 exit_code = -1;
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(output == "hello-zos");

    args.clear();
    args.push_back(executable);
    args.push_back("--exit-code");
    output.clear();
    exit_code = 0;
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 7);
    ASSERT_TEST(output == "bye");

    args.clear();
    args.push_back(executable);
    args.push_back("--print-arg");
    args.push_back("hello world");
    output.clear();
    exit_code = 0;
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(output == "hello world");

    args.clear();
    args.push_back(executable);
    args.push_back("--print-arg");
    args.push_back("many-args");
    for (int index = 0; index < 20; ++index)
    {
        args.push_back("x");
    }
    output.clear();
    exit_code = 0;
    ASSERT_TEST(zos_process::run_capture(args, output, exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(output == "many-args");

    const char* raw_args[] = { executable.c_str(), "--print-echo", nullptr };
    char buffer[64] = "unchanged";
    exit_code = -1;
    ASSERT_TEST(zos_process::run_capture(raw_args, buffer, sizeof(buffer), exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(strcmp(buffer, "hello-zos") == 0);

    char small_buffer[5] = "abcd";
    exit_code = -1;
    ASSERT_TEST(zos_process::run_capture(raw_args, small_buffer, sizeof(small_buffer), exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(strcmp(small_buffer, "hell") == 0);

    const char* raw_arg_args[] = { executable.c_str(), "--print-arg", "hello world", nullptr };
    char arg_buffer[64] = "unchanged";
    exit_code = -1;
    ASSERT_TEST(zos_process::run_capture(raw_arg_args, arg_buffer, sizeof(arg_buffer), exit_code) == zos_status::kOk);
    ASSERT_TEST(exit_code == 0);
    ASSERT_TEST(strcmp(arg_buffer, "hello world") == 0);
    return 0;
}

int main(int argc, char* argv[])
{
    if (argc > 1 && strcmp(argv[1], "--print-echo") == 0)
    {
        printf("hello-zos");
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--exit-code") == 0)
    {
        printf("bye");
        return 7;
    }
    if (argc > 1 && strcmp(argv[1], "--print-arg") == 0)
    {
        if (argc > 2)
        {
            printf("%s", argv[2]);
        }
        return 0;
    }

    ztest_init();
    ASSERT_TEST(test_process_errors() == 0);
    ASSERT_TEST(test_process_capture() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
