/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <vector>
#include "test_common.h"
#include "zos_system.h"

s32 test_system_queries()
{
    u32 cpu_count = 0;
    ASSERT_TEST(zos_system::cpu_count(cpu_count) == zos_status::kOk);
    ASSERT_TEST(cpu_count >= 1);

    u64 page_size = 0;
    ASSERT_TEST(zos_system::page_size(page_size) == zos_status::kOk);
    ASSERT_TEST(page_size > 0);
    ASSERT_TEST((page_size & (page_size - 1)) == 0);

    s64 pid = 0;
    ASSERT_TEST(zos_system::process_id(pid) == zos_status::kOk);
    ASSERT_TEST(pid > 0);

    ASSERT_TEST(zos_system::sleep_ms(1) == zos_status::kOk);
    ASSERT_TEST(zos_system::sleep_us(1000) == zos_status::kOk);
    return 0;
}

s32 test_discard_pages()
{
    u64 page_size = 0;
    ASSERT_TEST(zos_system::page_size(page_size) == zos_status::kOk);
    ASSERT_TEST(zos_system::discard_pages(nullptr, 0) == zos_status::kOk);
    ASSERT_TEST(zos_system::discard_pages(nullptr, static_cast<size_t>(page_size)) == zos_status::kInvalidArgument);
    std::vector<char> buffer(static_cast<size_t>(page_size) * 2);
    uintptr_t address = reinterpret_cast<uintptr_t>(&buffer[0]);
    uintptr_t aligned = (address + static_cast<uintptr_t>(page_size) - 1) & ~(static_cast<uintptr_t>(page_size) - 1);
    ASSERT_TEST(zos_system::discard_pages(reinterpret_cast<void*>(aligned), static_cast<size_t>(page_size)) == zos_status::kOk);
    ASSERT_TEST(zos_system::discard_pages(reinterpret_cast<void*>(address + 1), static_cast<size_t>(page_size)) == zos_status::kInvalidArgument);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_system_queries() == 0);
    ASSERT_TEST(test_discard_pages() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
