/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <string>
#include "test_common.h"
#include "zos_symbol.h"

s32 test_symbol()
{
    std::string output = "not-empty";
    ASSERT_TEST(zos_symbol::demangle(static_cast<const char*>(nullptr), output) == zos_status::kInvalidArgument);
    ASSERT_TEST(output.empty());

    ASSERT_TEST(zos_symbol::demangle("", output) == zos_status::kInvalidArgument);
    ASSERT_TEST(output.empty());

    ASSERT_TEST(zos_symbol::demangle("plain_name", output) == zos_status::kOk);
    ASSERT_TEST(output == "plain_name");

#if defined(_WIN32)
    output.clear();
    s32 ret = zos_symbol::demangle("?foo@@YAXXZ", output);
    ASSERT_TEST(ret == zos_status::kOk || ret == zos_status::kNotSupported);
    ASSERT_TEST(!output.empty());
    if (ret == zos_status::kOk)
    {
        ASSERT_TEST(output.find("foo") != std::string::npos);
    }
#else
    ASSERT_TEST(zos_symbol::demangle("_Z3foov", output) == zos_status::kOk);
    ASSERT_TEST(output == "foo()");

    output.clear();
    ASSERT_TEST(zos_symbol::demangle("_Zinvalid", output) == zos_status::kNotSupported);
    ASSERT_TEST(output == "_Zinvalid");
#endif
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_symbol() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
