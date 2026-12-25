/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include <string.h>
#include "test_common.h"
#include "zmd5.h"


s32 test_vectors()
{
    const char* inputs[] = {
        "",
        "a",
        "abc",
        "message digest",
        "abcdefghijklmnopqrstuvwxyz",
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789",
        "12345678901234567890123456789012345678901234567890123456789012345678901234567890",
    };
    const char* expects[] = {
        "d41d8cd98f00b204e9800998ecf8427e",
        "0cc175b9c0f1b6a831c399e269772661",
        "900150983cd24fb0d6963f7d28e17f72",
        "f96b697d7cb7938d525a2f31aaf161d0",
        "c3fcd3d76192e4007dfb496cca67e13b",
        "d174ab98d277d9f5a5611c2c9f419d9f",
        "57edf4a22be3c955ac49da2e2107b67a",
    };
    for (u32 i = 0; i < 7; i++)
    {
        unsigned char result[16] = {0};
        size_t length = strlen(inputs[i]);
        ASSERT_TEST(zmd5::digest(inputs[i], length, result) == zmd5::kOk);
        ASSERT_TEST(zmd5::to_hex(result) == expects[i]);
        std::string upper_expect = expects[i];
        for (u32 j = 0; j < upper_expect.size(); j++)
        {
            if (upper_expect[j] >= 'a' && upper_expect[j] <= 'f')
            {
                upper_expect[j] = (char)(upper_expect[j] - 'a' + 'A');
            }
        }
        ASSERT_TEST(zmd5::to_hex(result, true) == upper_expect);
    }
    return 0;
}

s32 test_incremental()
{
    const char* text = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";
    size_t length = strlen(text);
    unsigned char one_shot[16] = {0};
    ASSERT_TEST(zmd5::digest(text, length, one_shot) == zmd5::kOk);

    zmd5 md5_ctx;
    for (size_t offset = 0; offset < length; offset++)
    {
        ASSERT_TEST(md5_ctx.update(text + offset, 1) == zmd5::kOk);
    }
    unsigned char incremental[16] = {0};
    ASSERT_TEST(md5_ctx.final(incremental) == zmd5::kOk);
    ASSERT_TEST(memcmp(one_shot, incremental, 16) == 0);

    u32 value = 0x12345678;
    zmd5 typed_ctx;
    ASSERT_TEST(typed_ctx.update(value) == zmd5::kOk);
    unsigned char typed_result[16] = {0};
    ASSERT_TEST(typed_ctx.final(typed_result) == zmd5::kOk);
    unsigned char raw_result[16] = {0};
    ASSERT_TEST(zmd5::digest(&value, sizeof(value), raw_result) == zmd5::kOk);
    ASSERT_TEST(memcmp(typed_result, raw_result, 16) == 0);

    ASSERT_TEST(md5_ctx.update(nullptr, 0) == zmd5::kOk);
    ASSERT_TEST(md5_ctx.update(nullptr, 1) == zmd5::kErrorInvalid);
    ASSERT_TEST(md5_ctx.final(nullptr) == zmd5::kErrorInvalid);
    ASSERT_TEST(zmd5::digest("a", 1, nullptr) == zmd5::kErrorInvalid);
    ASSERT_TEST(zmd5::to_hex(nullptr).empty());
    ASSERT_TEST(zmd5::digest_hex("abc", 3) == std::string("900150983cd24fb0d6963f7d28e17f72"));
    ASSERT_TEST(zmd5::digest_hex("abc", 3, true) == std::string("900150983CD24FB0D6963F7D28E17F72"));
    ASSERT_TEST(zmd5::digest_text_hex("abc") == std::string("900150983cd24fb0d6963f7d28e17f72"));
    ASSERT_TEST(zmd5::digest_text_hex("abc", true) == std::string("900150983CD24FB0D6963F7D28E17F72"));
    ASSERT_TEST(zmd5::digest_text_hex("") == std::string("d41d8cd98f00b204e9800998ecf8427e"));
    ASSERT_TEST(zmd5::digest_hex(nullptr, 1).empty());

    unsigned char reused[16] = {0};
    ASSERT_TEST(md5_ctx.final(reused) == zmd5::kOk);
    ASSERT_TEST(zmd5::to_hex(reused) == "d41d8cd98f00b204e9800998ecf8427e");
    return 0;
}

s32 test_long_input()
{
    unsigned char data[1024];
    for (u32 i = 0; i < sizeof(data); i++)
    {
        data[i] = (unsigned char)(i & 0xff);
    }
    unsigned char part_1[16] = {0};
    unsigned char part_2[16] = {0};
    ASSERT_TEST(zmd5::digest(data, 64, part_1) == zmd5::kOk);
    ASSERT_TEST(zmd5::digest(data, 65, part_2) == zmd5::kOk);
    ASSERT_TEST(memcmp(part_1, part_2, 16) != 0);
    zmd5 md5_ctx;
    ASSERT_TEST(md5_ctx.update(data, 300) == zmd5::kOk);
    ASSERT_TEST(md5_ctx.update(data + 300, sizeof(data) - 300) == zmd5::kOk);
    unsigned char split[16] = {0};
    ASSERT_TEST(md5_ctx.final(split) == zmd5::kOk);
    unsigned char whole[16] = {0};
    ASSERT_TEST(zmd5::digest(data, sizeof(data), whole) == zmd5::kOk);
    ASSERT_TEST(memcmp(split, whole, 16) == 0);
    return 0;
}

int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zmd5_test begin. ";

    ASSERT_TEST(test_vectors() == 0);
    ASSERT_TEST(test_incremental() == 0);
    ASSERT_TEST(test_long_input() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
