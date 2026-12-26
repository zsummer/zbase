/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include "test_common.h"
#include "zos.h"

s32 test_status()
{
    ASSERT_TEST(zos_status::kOk == 0);
    ASSERT_TEST(zos_status::kInvalidArgument < 0);
    ASSERT_TEST(zos_status::kNotSupported < 0);
    ASSERT_TEST(zos_status::kSystemError < 0);
    ASSERT_TEST(zos_status::is_ok(zos_status::kOk));
    ASSERT_TEST(!zos_status::is_ok(zos_status::kInvalidArgument));
    ASSERT_TEST(strcmp(zos_status::error_string(zos_status::kOk), "ok") == 0);
    ASSERT_TEST(strcmp(zos_status::error_string(zos_status::kNotFound), "not found") == 0);
    ASSERT_TEST(strcmp(zos_status::error_string(zos_status::kNotSupported), "not supported") == 0);
    ASSERT_TEST(zos_status::error_string(12345) != nullptr);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_status() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
