/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include "test_common.h"
#include "zring_history.h"

using ring_history_u32_4 = zring_history<u32, 4>;

s32 test_basic()
{
    ring_history_u32_4 ring;
    u32 output[4] = {0, 0, 0, 0};
    u32 output_count = 99;
    ASSERT_TEST(ring.size() == 0);
    ASSERT_TEST(ring.copy_latest(output, 4, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 0);

    ASSERT_TEST(ring.push(1) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.push(2) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.size() == 2);
    ASSERT_TEST(ring.copy_latest(output, 4, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 2);
    ASSERT_TEST(output[0] == 1);
    ASSERT_TEST(output[1] == 2);

    ASSERT_TEST(ring.push(3) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.push(4) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.push(5) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.push(6) == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.size() == 4);
    ASSERT_TEST(ring.copy_latest(output, 4, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 4);
    ASSERT_TEST(output[0] == 3);
    ASSERT_TEST(output[1] == 4);
    ASSERT_TEST(output[2] == 5);
    ASSERT_TEST(output[3] == 6);

    ASSERT_TEST(ring.copy_latest(output, 2, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 2);
    ASSERT_TEST(output[0] == 5);
    ASSERT_TEST(output[1] == 6);

    ASSERT_TEST(ring.copy_latest(nullptr, 0, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 0);
    ASSERT_TEST(ring.copy_latest(nullptr, 2, output_count) == ring_history_u32_4::kErrorInvalid);
    ASSERT_TEST(output_count == 0);

    ASSERT_TEST(ring.reset() == ring_history_u32_4::kOk);
    ASSERT_TEST(ring.size() == 0);
    ASSERT_TEST(ring.copy_latest(output, 4, output_count) == ring_history_u32_4::kOk);
    ASSERT_TEST(output_count == 0);
    return 0;
}

int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zring_history_test begin. ";

    ASSERT_TEST(test_basic() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
