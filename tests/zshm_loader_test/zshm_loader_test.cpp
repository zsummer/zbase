
/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/

#include "fn_log.h"
#include "zprof.h"
#include "test_common.h"
#include "zshm_loader.h"
#include <memory>
#include <stdio.h>
#include <string.h>
#include <zarray.h>


using shm_header = zarray<u32, 100>;



s32 shm_loader_base_test()
{
    u32 mem_size = sizeof(shm_header);

    zshm_loader loader_svr(false, 1987090, mem_size);
    zshm_loader loader_clt(false, 1987090, mem_size);


    ASSERT_TEST(loader_svr.check() != 0);
    ASSERT_TEST(loader_svr.create() == 0);
    new (loader_svr.shm_mnt_addr()) shm_header;
    shm_header* header = (shm_header*)loader_svr.shm_mnt_addr();
    for (u32 i = 0; i < 100; i++)
    {
        header->push_back(i);
    }
    ASSERT_TEST(loader_svr.detach() == 0);



    ASSERT_TEST(loader_clt.check() == 0);
    ASSERT_TEST(loader_clt.attach() == 0);
    
    header = (shm_header*)loader_clt.shm_mnt_addr();

    ASSERT_TEST(header->size() == 100);

    for (u32 i = 0; i < 100; i++)
    {
        ASSERT_TEST_NOLOG(header->at(i) == i);
    }
    ASSERT_TEST(loader_svr.destroy() == 0);
    ASSERT_TEST(loader_clt.destroy() == 0);


    loader_clt.init(false, 1987090, mem_size);
    ASSERT_TEST(loader_clt.check() != 0);

    return 0;
}



s32 shm_loader_unix_test()
{
    u32 mem_size = sizeof(shm_header);

    zshm_loader loader_svr(false, 1987090, mem_size);

    ASSERT_TEST(loader_svr.check()!= 0);
    ASSERT_TEST(loader_svr.create(0x0000700000000000) == 0);
    if (loader_svr.shm_mnt_addr() != (void*)0x0000700000000000ULL)
    {
        LogError() << "mnt addr:" << loader_svr.shm_mnt_addr();
    }

    new (loader_svr.shm_mnt_addr()) shm_header;
    shm_header* header = (shm_header*)loader_svr.shm_mnt_addr();
    for (u32 i = 0; i < 100; i++)
    {
        header->push_back(i);
    }
    ASSERT_TEST(loader_svr.detach() == 0);
    ASSERT_TEST(loader_svr.destroy() == 0);
    ASSERT_TEST(loader_svr.check() != 0);
    return 0;
}


#ifndef WIN32
// 进程内存上的框架不预留交换空间 内核在映射的标志里把它记为 nr
static bool heap_mapping_no_reserve(void* addr)
{
    FILE* fp = fopen("/proc/self/smaps", "r");
    if (fp == nullptr)
    {
        return true;
    }
    char line[256];
    u64 target = (u64)addr;
    bool in_range = false;
    while (fgets(line, sizeof(line), fp) != nullptr)
    {
        u64 start = 0;
        u64 end = 0;
        if (sscanf(line, "%llx-%llx", &start, &end) == 2)
        {
            in_range = target >= start && target < end;
        }
        else if (in_range && strncmp(line, "VmFlags:", 8) == 0)
        {
            bool no_reserve = false;
            char* save = nullptr;
            for (char* flag = strtok_r(line, " \t\n", &save); flag != nullptr; flag = strtok_r(nullptr, " \t\n", &save))
            {
                if (strcmp(flag, "nr") == 0)
                {
                    no_reserve = true;
                }
            }
            fclose(fp);
            return no_reserve;
        }
    }
    fclose(fp);
    return false;
}
#endif

s32 shm_loader_heap_test()
{
    zshm_loader heap_loader(true, 198709, 4 * 1024 * 1024);

    ASSERT_TEST(heap_loader.check() != 0);
    ASSERT_TEST(heap_loader.create() == 0);
    ASSERT_TEST(heap_loader.shm_mnt_addr() != nullptr);

    new (heap_loader.shm_mnt_addr()) shm_header;
    shm_header* header = (shm_header*)heap_loader.shm_mnt_addr();
    for (u32 i = 0; i < 100; i++)
    {
        header->push_back(i);
    }
    ASSERT_TEST(header->size() == 100);

#ifndef WIN32
    ASSERT_TEST(heap_mapping_no_reserve(heap_loader.shm_mnt_addr()));
#endif
    ASSERT_TEST(heap_loader.detach() == 0);

    // 映射失败时返回错误码并保持未挂接 原实现只判空 失败的映射会被当成成功
    zshm_loader failed_loader(true, 198709, (s64)1 << 62);
    ASSERT_TEST(failed_loader.create() == zshm_errno::E_CREATE_SHM_MAPPING_FAILED);
    ASSERT_TEST(failed_loader.shm_mnt_addr() == nullptr);
    return 0;
}




s32 shm_loader_stress_test()
{
    u32 mem_size = sizeof(shm_header);

    zshm_loader shm_loader(false, 198709, mem_size);
    zshm_loader heap_loader(true, 198709, 2000 * 1024 * 1024);
    ASSERT_TEST(shm_loader.check() != 0);
    ASSERT_TEST(shm_loader.create() == 0);
    ASSERT_TEST(heap_loader.check() != 0);
    ASSERT_TEST(heap_loader.create() == 0);

    shm_header& shm = *(shm_header*)shm_loader.shm_mnt_addr();
    shm_header& heap = *(shm_header*)heap_loader.shm_mnt_addr();
    if (true)
    {
        PROF_DEFINE_AUTO_MULTI_ANON_RECORD(cost, 1000 * 10000, "shm push pop");
        for (u32 i = 0; i < 1000*10000; i++)
        {
            shm.push_back(i);
            volatile int a = shm.size();
            (void)a;
            shm.pop_back();
            
        }
    }

    
    if (true)
    {
        PROF_DEFINE_AUTO_MULTI_ANON_RECORD(cost, 1000 * 10000, "heap push pop");
        for (u32 i = 0; i < 1000 * 10000; i++)
        {
            heap.push_back(i);
            volatile int a = shm.size();
            (void)a;
            heap.pop_back();
        }
    }

    if (true)
    {
        PROF_DEFINE_AUTO_MULTI_ANON_RECORD(cost, 1000 * 10000, "shm push pop");
        for (u32 i = 0; i < 1000 * 10000; i++)
        {
            shm.push_back(i);
            volatile int a = shm.size();
            (void)a;
            shm.pop_back();
        }
    }
    if (true)
    {
        PROF_DEFINE_AUTO_MULTI_ANON_RECORD(cost, 1000 * 10000, "heap push pop");
        for (u32 i = 0; i < 1000 * 10000; i++)
        {
            heap.push_back(i);
            volatile int a = shm.size();
            (void)a;
            heap.pop_back();
        }
    }


    

    ASSERT_TEST(shm_loader.detach() == 0);
    ASSERT_TEST(shm_loader.destroy() == 0);
    ASSERT_TEST(heap_loader.detach() == 0);
    ASSERT_TEST(heap_loader.destroy() == 0);
    return 0;
}


int main(int argc, char *argv[])
{
    ztest_init();

    ASSERT_TEST(shm_loader_base_test() == 0);
    ASSERT_TEST(shm_loader_stress_test() == 0);

#ifdef WIN32
#else
    ASSERT_TEST(shm_loader_unix_test() == 0);
#endif // WIN32

    ASSERT_TEST(shm_loader_heap_test() == 0);

    (void)zshm_errno::str(zshm_errno::E_SUCCESS);

    LogInfo() << "all test finish .";
    return 0;
}


