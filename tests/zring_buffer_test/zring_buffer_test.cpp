/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include <thread>
#include <vector>
#include <atomic>
#include "test_common.h"
#include "zring_buffer.h"

using ring_u32_4 = zring_buffer<u32, 4>;
using ring_u64_1024 = zring_buffer<u64, 1024>;

static constexpr u32 kProducerCount = 4;
static constexpr u32 kItemCountPerProducer = 20000;
static constexpr u32 kTotalCount = kProducerCount * kItemCountPerProducer;


s32 test_basic()
{
    zring_buffer<u32, 4> ring;
    ASSERT_TEST(ring.size() == 0);

    u32 index_1 = 0;
    u32* item_1 = nullptr;
    ASSERT_TEST(ring.hold(index_1, item_1) == ring_u32_4::kOk);
    ASSERT_TEST(item_1 != nullptr);
    *item_1 = 11;

    u32 index_2 = 0;
    u32* item_2 = nullptr;
    ASSERT_TEST(ring.hold(index_2, item_2) == ring_u32_4::kOk);
    ASSERT_TEST(item_2 != nullptr);
    *item_2 = 22;

    u32 proc_index = 0;
    u32* proc_item = nullptr;
    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kErrorEmpty);

    ASSERT_TEST(ring.push(index_2) == ring_u32_4::kOk);
    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kErrorEmpty);

    ASSERT_TEST(ring.push(index_1) == ring_u32_4::kOk);
    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kOk);
    ASSERT_TEST(proc_index == index_1);
    ASSERT_TEST(*proc_item == 11);
    ASSERT_TEST(ring.finish(proc_index) == ring_u32_4::kOk);

    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kOk);
    ASSERT_TEST(proc_index == index_2);
    ASSERT_TEST(*proc_item == 22);
    ASSERT_TEST(ring.finish(proc_index) == ring_u32_4::kOk);

    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kErrorEmpty);
    ASSERT_TEST(ring.size() == 0);
    return 0;
}

s32 test_full_and_release()
{
    zring_buffer<u32, 4> ring;
    u32 indices[3] = {0, 0, 0};
    u32* items[3] = {nullptr, nullptr, nullptr};
    for (u32 i = 0; i < 3; i++)
    {
        ASSERT_TEST(ring.hold(indices[i], items[i]) == ring_u32_4::kOk);
        *items[i] = i + 1;
    }
    u32 extra_index = 0;
    u32* extra_item = nullptr;
    ASSERT_TEST(ring.hold(extra_index, extra_item) == ring_u32_4::kErrorFull);

    ASSERT_TEST(ring.push(indices[0]) == ring_u32_4::kOk);
    ASSERT_TEST(ring.push(indices[0]) == ring_u32_4::kErrorInvalid);
    ASSERT_TEST(ring.push(99) == ring_u32_4::kErrorInvalid);

    u32 proc_index = 0;
    u32* proc_item = nullptr;
    ASSERT_TEST(ring.proc(proc_index, proc_item) == ring_u32_4::kOk);
    ASSERT_TEST(*proc_item == 1);
    ASSERT_TEST(ring.finish(proc_index) == ring_u32_4::kOk);
    ASSERT_TEST(ring.finish(proc_index) == ring_u32_4::kErrorInvalid);

    ASSERT_TEST(ring.hold(extra_index, extra_item) == ring_u32_4::kOk);
    ASSERT_TEST(extra_index == 3);
    ASSERT_TEST(ring.reset() == ring_u32_4::kOk);
    ASSERT_TEST(ring.size() == 0);
    ASSERT_TEST(ring.hold(extra_index, extra_item) == ring_u32_4::kOk);
    ASSERT_TEST(extra_index == 0);
    return 0;
}

s32 test_multithread()
{
    zring_buffer<u64, 1024> ring;
    std::atomic<u32> bad_count(0);
    std::atomic<u32> received_count(0);

    std::thread consumer([&]() {
        u32 last_seq[kProducerCount] = {0, 0, 0, 0};
        u32 got = 0;
        while (got < kTotalCount)
        {
            u32 proc_index = 0;
            u64* proc_item = nullptr;
            if (ring.proc(proc_index, proc_item) != ring_u64_1024::kOk)
            {
                std::this_thread::yield();
                continue;
            }
            u64 value = *proc_item;
            u32 producer_id = (u32)(value >> 32);
            u32 seq = (u32)(value & 0xffffffff);
            if (producer_id >= kProducerCount || seq != last_seq[producer_id] + 1)
            {
                bad_count++;
            }
            else
            {
                last_seq[producer_id] = seq;
            }
            got++;
            received_count++;
            ring.finish(proc_index);
        }
    });

    std::vector<std::thread> producers;
    for (u32 producer_id = 0; producer_id < kProducerCount; producer_id++)
    {
        producers.emplace_back([&, producer_id]() {
            for (u32 seq = 1; seq <= kItemCountPerProducer; seq++)
            {
                u32 hold_index = 0;
                u64* hold_item = nullptr;
                while (ring.hold(hold_index, hold_item) != ring_u64_1024::kOk)
                {
                    std::this_thread::yield();
                }
                *hold_item = ((u64)producer_id << 32) | seq;
                while (ring.push(hold_index) != ring_u64_1024::kOk)
                {
                    std::this_thread::yield();
                }
            }
        });
    }

    for (auto& producer : producers)
    {
        producer.join();
    }
    consumer.join();

    ASSERT_TEST(bad_count.load() == 0);
    ASSERT_TEST(received_count.load() == kTotalCount);
    ASSERT_TEST(ring.size() == 0);
    return 0;
}


int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zring_buffer_test begin. ";

    ASSERT_TEST(test_basic() == 0);
    ASSERT_TEST(test_full_and_release() == 0);
    ASSERT_TEST(test_multithread() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
