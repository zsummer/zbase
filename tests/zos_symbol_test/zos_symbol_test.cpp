/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <string>
#include <string.h>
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

    char buffer[32] = "not-empty";
    ASSERT_TEST(zos_symbol::demangle("plain_name", buffer, sizeof(buffer)) == zos_status::kOk);
    ASSERT_TEST(strcmp(buffer, "plain_name") == 0);

    char small_buffer[4] = "abc";
    ASSERT_TEST(zos_symbol::demangle("plain_name", small_buffer, sizeof(small_buffer)) == zos_status::kBufferTooSmall);
    ASSERT_TEST(strcmp(small_buffer, "") == 0);

#if defined(_WIN32)
    s32 win_ret = zos_symbol::demangle("?foo@@YAXXZ", buffer, sizeof(buffer));
    ASSERT_TEST(win_ret == zos_status::kOk || win_ret == zos_status::kNotSupported);
    ASSERT_TEST(buffer[0] != '\0');
#else
    ASSERT_TEST(zos_symbol::demangle("_Z3foov", buffer, sizeof(buffer)) == zos_status::kOk);
    ASSERT_TEST(strcmp(buffer, "foo()") == 0);

    ASSERT_TEST(zos_symbol::demangle("_Zinvalid", buffer, sizeof(buffer)) == zos_status::kNotSupported);
    ASSERT_TEST(strcmp(buffer, "_Zinvalid") == 0);
#endif
    return 0;
}

s32 test_normalize_type_name()
{
    std::string output = "not-empty";
    ASSERT_TEST(zos_symbol::normalize_type_name(static_cast<const char*>(nullptr), output) == zos_status::kInvalidArgument);
    ASSERT_TEST(output.empty());

    ASSERT_TEST(zos_symbol::normalize_type_name("", output) == zos_status::kInvalidArgument);
    ASSERT_TEST(output.empty());

    ASSERT_TEST(zos_symbol::normalize_type_name("plain_name", output) == zos_status::kOk);
    ASSERT_TEST(output == "plain_name");

#if defined(_WIN32)
    ASSERT_TEST(zos_symbol::normalize_type_name("class Foo", output) == zos_status::kOk);
    ASSERT_TEST(output == "Foo");

    ASSERT_TEST(zos_symbol::normalize_type_name("struct Bar", output) == zos_status::kOk);
    ASSERT_TEST(output == "Bar");
#else
    ASSERT_TEST(zos_symbol::normalize_type_name("3Foo", output) == zos_status::kOk);
    ASSERT_TEST(output == "Foo");

    ASSERT_TEST(zos_symbol::normalize_type_name("N3Foo3BarE", output) == zos_status::kOk);
    ASSERT_TEST(output == "Foo::Bar");

    ASSERT_TEST(zos_symbol::normalize_type_name("7Foo Bar", output) == zos_status::kOk);
    ASSERT_TEST(output == "Foo Bar");

    ASSERT_TEST(zos_symbol::normalize_type_name("3FooBar", output) == zos_status::kOk);
    ASSERT_TEST(output == "3FooBar");
#endif

    char buffer[32] = "not-empty";
    ASSERT_TEST(zos_symbol::normalize_type_name("plain_name", buffer, sizeof(buffer)) == zos_status::kOk);
    ASSERT_TEST(strcmp(buffer, "plain_name") == 0);

    char small_buffer[4] = "abc";
    ASSERT_TEST(zos_symbol::normalize_type_name("plain_name", small_buffer, sizeof(small_buffer)) == zos_status::kBufferTooSmall);
    ASSERT_TEST(strcmp(small_buffer, "") == 0);

    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_symbol() == 0);
    ASSERT_TEST(test_normalize_type_name() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
