/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <stdio.h>
#include <string>
#include "test_common.h"
#include "zos_test_common.h"
#include "zos_system.h"
#include "zfile_mapping.h"

s32 test_mapping_create_and_resize()
{
    char pid_buffer[32];
    s64 pid = 0;
    ASSERT_TEST(zos_system::process_id(pid) == zos_status::kOk);
    snprintf(pid_buffer, sizeof(pid_buffer), "%lld", static_cast<long long>(pid));
    std::string path = std::string("zos_mapping_test_") + pid_buffer + ".bin";
    std::string missing = std::string("zos_mapping_missing_") + pid_buffer + ".bin";

    s64 size = 4096;
    zfile_mapping mapping;
    ASSERT_TEST(mapping.mapping_create(nullptr, size, false) != 0);
    ASSERT_TEST(mapping.mapping_create(path.c_str(), 0, false) != 0);
    ASSERT_TEST(mapping.mapping_res(missing.c_str(), true) != 0);
    ASSERT_TEST(!mapping.is_mapped());

    ASSERT_TEST(mapping.mapping_create(path.c_str(), size, false) == 0);
    ASSERT_TEST(mapping.is_mapped());
    ASSERT_TEST(mapping.file_size() == size);
    ASSERT_TEST(mapping.lock_shared() == 0);
    mapping.file_data_mutable()[0] = 'z';
    mapping.file_data_mutable()[1] = 'o';
    mapping.file_data_mutable()[2] = 's';
    ASSERT_TEST(mapping.unlock() == 0);
    ASSERT_TEST(mapping.unmap_res() == 0);
    ASSERT_TEST(!mapping.is_mapped());

    ASSERT_TEST(mapping.mapping_res(path.c_str(), true) == 0);
    ASSERT_TEST(mapping.file_size() == size);
    ASSERT_TEST(mapping.file_data()[0] == 'z');
    ASSERT_TEST(mapping.file_data()[1] == 'o');
    ASSERT_TEST(mapping.file_data()[2] == 's');
    ASSERT_TEST(mapping.lock_shared() == 0);
    ASSERT_TEST(mapping.unlock() == 0);
    ASSERT_TEST(mapping.unmap_res() == 0);

    ASSERT_TEST(zfile_mapping::resize_file(path.c_str(), 2048) == 0);
    ASSERT_TEST(mapping.mapping_res(path.c_str(), false) == 0);
    ASSERT_TEST(mapping.file_size() == 2048);
    ASSERT_TEST(mapping.file_data()[0] == 'z');
    ASSERT_TEST(mapping.unmap_res() == 0);

    remove(path.c_str());
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_mapping_create_and_resize() == 0);
    LogInfo() << "all test finish .";
    return 0;
}
