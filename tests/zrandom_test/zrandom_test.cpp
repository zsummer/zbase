/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include <limits>
#include "test_common.h"
#include "zrandom.h"


s32 test_deterministic()
{
    zrandom first(12345);
    zrandom second(12345);
    zrandom different(12346);
    bool all_same = true;
    bool all_different = true;
    for (u32 i = 0; i < 1000; i++)
    {
        u32 value_1 = first.next_u32();
        u32 value_2 = second.next_u32();
        u32 value_3 = different.next_u32();
        if (value_1 != value_2)
        {
            all_same = false;
        }
        if (value_1 == value_3)
        {
            all_different = false;
        }
    }
    ASSERT_TEST(all_same);
    ASSERT_TEST(all_different);

    zrandom copied(first);
    ASSERT_TEST(copied.next_u64() == first.next_u64());
    zrandom assigned;
    assigned = second;
    ASSERT_TEST(assigned.next_u64() == second.next_u64());
    return 0;
}

s32 test_ranges()
{
    zrandom random(777);
    for (u32 i = 0; i < 10000; i++)
    {
        u32 value = random.range(10u, 20u);
        ASSERT_TEST(value >= 10u && value <= 20u);
        ASSERT_TEST(random.range(5u, 5u) == 5u);
        u32 reversed = random.range(20u, 10u);
        ASSERT_TEST(reversed >= 10u && reversed <= 20u);
        s32 signed_value = random.range(-10, 10);
        ASSERT_TEST(signed_value >= -10 && signed_value <= 10);
        ASSERT_TEST(random.range(-3, -3) == -3);
        s32 full_range = random.range(std::numeric_limits<s32>::min(), std::numeric_limits<s32>::max());
        (void)full_range;
    }

    u32 counts[3] = {0, 0, 0};
    for (u32 i = 0; i < 30000; i++)
    {
        u32 value = random.range(0u, 2u);
        ASSERT_TEST(value <= 2u);
        counts[value]++;
    }
    for (u32 i = 0; i < 3; i++)
    {
        ASSERT_TEST(counts[i] > 8000);
        ASSERT_TEST(counts[i] < 12000);
    }
    return 0;
}

s32 test_real_and_chance()
{
    zrandom random(888);
    for (u32 i = 0; i < 10000; i++)
    {
        double double_value = random.next_double();
        ASSERT_TEST(double_value >= 0.0 && double_value < 1.0);
        float float_value = random.next_float();
        ASSERT_TEST(float_value >= 0.0f && float_value < 1.0f);
        double uniform_value = random.uniform_double(-2.0, 3.0);
        ASSERT_TEST(uniform_value >= -2.0 && uniform_value < 3.0);
        float uniform_float_value = random.uniform_float(-2.0f, 3.0f);
        ASSERT_TEST(uniform_float_value >= -2.0f && uniform_float_value < 3.0f);
        ASSERT_TEST(random.uniform_double(2.0, 2.0) == 2.0);
        double reversed = random.uniform_double(3.0, -2.0);
        ASSERT_TEST(reversed >= -2.0 && reversed < 3.0);
    }

    ASSERT_TEST(!random.chance(0, 100));
    ASSERT_TEST(!random.chance(10, 0));
    ASSERT_TEST(random.chance(100, 100));
    ASSERT_TEST(random.chance(200, 100));
    u32 hit_count = 0;
    for (u32 i = 0; i < 20000; i++)
    {
        if (random.chance(1, 2))
        {
            hit_count++;
        }
    }
    ASSERT_TEST(hit_count > 9400);
    ASSERT_TEST(hit_count < 10600);
    return 0;
}

s32 test_weighted()
{
    zrandom random(999);
    ASSERT_TEST(random.pick_weighted(nullptr, 0) == -1);
    u32 empty_count = 0;
    ASSERT_TEST(random.pick_weighted(nullptr, empty_count) == -1);
    u32 zero_weights[3] = {0, 0, 0};
    ASSERT_TEST(random.pick_weighted(zero_weights, 3) == -1);
    u32 single_weights[3] = {0, 5, 0};
    ASSERT_TEST(random.pick_weighted(single_weights, 3) == 1);
    u32 left_weights[2] = {1, 0};
    ASSERT_TEST(random.pick_weighted(left_weights, 2) == 0);
    u32 right_weights[2] = {0, 1};
    ASSERT_TEST(random.pick_weighted(right_weights, 2) == 1);

    u32 balanced_weights[2] = {1, 1};
    u32 counts[2] = {0, 0};
    for (u32 i = 0; i < 20000; i++)
    {
        s32 index = random.pick_weighted(balanced_weights, 2);
        ASSERT_TEST(index >= 0 && index < 2);
        counts[index]++;
    }
    ASSERT_TEST(counts[0] > 9400);
    ASSERT_TEST(counts[0] < 10600);

    u32 huge_weights[2] = {0xffffffffu, 0xffffffffu};
    bool valid_index = true;
    for (u32 i = 0; i < 1000; i++)
    {
        s32 index = random.pick_weighted(huge_weights, 2);
        if (index < 0 || index >= 2)
        {
            valid_index = false;
        }
    }
    ASSERT_TEST(valid_index);
    return 0;
}

int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zrandom_test begin. ";

    ASSERT_TEST(test_deterministic() == 0);
    ASSERT_TEST(test_ranges() == 0);
    ASSERT_TEST(test_real_and_chance() == 0);
    ASSERT_TEST(test_weighted() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
