/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include "test_common.h"
#include "zos_compiler.h"

s32 test_compiler()
{
    ASSERT_TEST(zos_compiler::likely(true));
    ASSERT_TEST(!zos_compiler::likely(false));
    ASSERT_TEST(zos_compiler::unlikely(true));
    ASSERT_TEST(!zos_compiler::unlikely(false));

    ASSERT_TEST(zos_compiler::clz32(0) == 32);
    ASSERT_TEST(zos_compiler::clz32(1) == 31);
    ASSERT_TEST(zos_compiler::clz32(0x80000000u) == 0);
    ASSERT_TEST(zos_compiler::ctz32(0) == 32);
    ASSERT_TEST(zos_compiler::ctz32(1) == 0);
    ASSERT_TEST(zos_compiler::ctz32(0x80000000u) == 31);
    ASSERT_TEST(zos_compiler::ffs32(0) == 0);
    ASSERT_TEST(zos_compiler::ffs32(1) == 1);
    ASSERT_TEST(zos_compiler::ffs32(8) == 4);

    ASSERT_TEST(zos_compiler::clz64(0) == 64);
    ASSERT_TEST(zos_compiler::clz64(1) == 63);
    ASSERT_TEST(zos_compiler::clz64(0x8000000000000000ull) == 0);
    ASSERT_TEST(zos_compiler::ctz64(0) == 64);
    ASSERT_TEST(zos_compiler::ctz64(1) == 0);
    ASSERT_TEST(zos_compiler::ctz64(0x8000000000000000ull) == 63);
    ASSERT_TEST(zos_compiler::ffs64(0) == 0);
    ASSERT_TEST(zos_compiler::ffs64(1) == 1);
    ASSERT_TEST(zos_compiler::ffs64(0x100) == 9);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_compiler() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
