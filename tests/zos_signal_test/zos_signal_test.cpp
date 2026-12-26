/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include <atomic>
#include <thread>
#include <vector>
#include "test_common.h"
#include "zos_signal.h"
#include "zos_system.h"

static std::atomic<int> g_simple_hits(0);
static std::atomic<int> g_last_signal(0);
static std::atomic<int> g_extended_hits(0);
static std::atomic<int> g_extended_signal(0);

static void simple_handler_a(int signal_id)
{
    g_simple_hits.fetch_add(1);
    g_last_signal.store(signal_id);
}

static void simple_handler_b(int signal_id)
{
    g_simple_hits.fetch_add(10);
    g_last_signal.store(signal_id);
}

static void extended_handler(int signal_id, const void* platform_info, void* platform_context)
{
    (void)platform_info;
    (void)platform_context;
    g_extended_hits.fetch_add(1);
    g_extended_signal.store(signal_id);
}

void concurrent_register_and_raise()
{
    for (int index = 0; index < 50; ++index)
    {
        zos_signal::set_handler(zos_signal::kSigUsr1, simple_handler_a);
        zos_signal::raise_signal(zos_signal::kSigUsr1);
    }
}

s32 test_signal_errors()
{
    ASSERT_TEST(zos_signal::set_handler(0, simple_handler_a) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::set_handler(999, simple_handler_a) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::set_handler(zos_signal::kSigTerm, nullptr) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::set_extended_handler(zos_signal::kSigTerm, nullptr) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::ignore(0) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::reset(999) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::raise_signal(0) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::send_signal(0, zos_signal::kSigTerm) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::send_signal(-1, zos_signal::kSigTerm) == zos_status::kInvalidArgument);
    ASSERT_TEST(zos_signal::send_signal(12345, 0) == zos_status::kInvalidArgument);
    return 0;
}

s32 test_signal_basic()
{
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigUsr1) == zos_status::kOk);
    ASSERT_TEST(zos_signal::set_handler(zos_signal::kSigUsr1, simple_handler_a) == zos_status::kOk);
    g_simple_hits.store(0);
    g_last_signal.store(0);
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigUsr1) == zos_status::kOk);
    ASSERT_TEST(g_simple_hits.load() == 1);
    ASSERT_TEST(g_last_signal.load() == zos_signal::kSigUsr1);

    ASSERT_TEST(zos_signal::set_handler(zos_signal::kSigUsr1, simple_handler_b) == zos_status::kOk);
    g_simple_hits.store(0);
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigUsr1) == zos_status::kOk);
    ASSERT_TEST(g_simple_hits.load() == 10);

    ASSERT_TEST(zos_signal::ignore(zos_signal::kSigUsr1) == zos_status::kOk);
    g_simple_hits.store(0);
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigUsr1) == zos_status::kOk);
    ASSERT_TEST(g_simple_hits.load() == 0);

    ASSERT_TEST(zos_signal::reset(zos_signal::kSigUsr1) == zos_status::kOk);
#if defined(_WIN32)
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigUsr1) == zos_status::kNotSupported);
#endif
    return 0;
}

s32 test_signal_extended()
{
    ASSERT_TEST(zos_signal::set_extended_handler(zos_signal::kSigTerm, extended_handler) == zos_status::kOk);
    g_extended_hits.store(0);
    g_extended_signal.store(0);
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigTerm) == zos_status::kOk);
    ASSERT_TEST(g_extended_hits.load() == 1);
    ASSERT_TEST(g_extended_signal.load() == zos_signal::kSigTerm);
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigTerm) == zos_status::kOk);

    ASSERT_TEST(zos_signal::set_extended_handler(zos_signal::kSigAlrm, extended_handler) == zos_status::kOk);
    g_extended_hits.store(0);
    ASSERT_TEST(zos_signal::raise_signal(zos_signal::kSigAlrm) == zos_status::kOk);
    ASSERT_TEST(g_extended_hits.load() == 1);
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigAlrm) == zos_status::kOk);
    return 0;
}

s32 test_signal_self_send()
{
    s64 pid = 0;
    ASSERT_TEST(zos_system::process_id(pid) == zos_status::kOk);
    ASSERT_TEST(zos_signal::set_handler(zos_signal::kSigUsr1, simple_handler_a) == zos_status::kOk);
    g_simple_hits.store(0);
    ASSERT_TEST(zos_signal::send_signal(pid, zos_signal::kSigUsr1) == zos_status::kOk);
    ASSERT_TEST(g_simple_hits.load() == 1);
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigUsr1) == zos_status::kOk);

    ASSERT_TEST(zos_signal::ignore(zos_signal::kSigPipe) == zos_status::kOk);
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigPipe) == zos_status::kOk);
    return 0;
}

s32 test_signal_threads()
{
    ASSERT_TEST(zos_signal::set_handler(zos_signal::kSigUsr1, simple_handler_a) == zos_status::kOk);
    g_simple_hits.store(0);
    std::vector<std::thread> threads;
    for (int index = 0; index < 4; ++index)
    {
        threads.push_back(std::thread(concurrent_register_and_raise));
    }
    for (size_t index = 0; index < threads.size(); ++index)
    {
        threads[index].join();
    }
    ASSERT_TEST(g_simple_hits.load() == 200);
    ASSERT_TEST(zos_signal::reset(zos_signal::kSigUsr1) == zos_status::kOk);
    return 0;
}

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;
    ztest_init();
    ASSERT_TEST(test_signal_errors() == 0);
    ASSERT_TEST(test_signal_basic() == 0);
    ASSERT_TEST(test_signal_extended() == 0);
    ASSERT_TEST(test_signal_self_send() == 0);
    ASSERT_TEST(test_signal_threads() == 0);
    for (int signal_id = zos_signal::kSigHup; signal_id <= zos_signal::kSigTrap; ++signal_id)
    {
        zos_signal::reset(signal_id);
    }
    LogInfo() << "all test finish .";
    return 0;
}
