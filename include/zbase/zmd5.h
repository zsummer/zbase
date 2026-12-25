/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
* MD5 implementation derived from mds src/base/md5.cpp and Colin Plumb public domain MD5.
*/




#pragma once
#ifndef ZMD5_H
#define ZMD5_H

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <string>
#include <type_traits>

//default use format compatible short type .
#if !defined(ZBASE_USE_OUTSIDE_TYPE) && !defined(ZBASE_USE_AHEAD_TYPE) && !defined(ZBASE_USE_DEFAULT_TYPE)
#define ZBASE_USE_DEFAULT_TYPE
#endif

//win & unix format incompatible
#ifdef ZBASE_USE_AHEAD_TYPE
using s8 = int8_t;
using u8 = uint8_t;
using s16 = int16_t;
using u16 = uint16_t;
using s32 = int32_t;
using u32 = uint32_t;
using s64 = int64_t;
using u64 = uint64_t;
using f32 = float;
using f64 = double;
#endif

#ifdef ZBASE_USE_DEFAULT_TYPE
using s8 = char;
using u8 = unsigned char;
using s16 = short int;
using u16 = unsigned short int;
using s32 = int;
using u32 = unsigned int;
using s64 = long long;
using u64 = unsigned long long;
using f32 = float;
using f64 = double;
#endif


class zmd5
{
public:
    static constexpr s32 kOk = 0;
    static constexpr s32 kErrorInvalid = -3;
    static constexpr u32 kDigestSize = 16;

    zmd5()
    {
        reset();
    }

    s32 reset()
    {
        state_[0] = 0x67452301;
        state_[1] = 0xefcdab89;
        state_[2] = 0x98badcfe;
        state_[3] = 0x10325476;
        total_size_ = 0;
        memset(buffer_, 0, sizeof(buffer_));
        return kOk;
    }

    s32 update(const void* data, size_t size)
    {
        if (data == nullptr && size > 0)
        {
            return kErrorInvalid;
        }
        if (size == 0)
        {
            return kOk;
        }
        const unsigned char* input = static_cast<const unsigned char*>(data);
        u32 used = (u32)(total_size_ & 63);
        total_size_ += size;
        if (used > 0)
        {
            u32 free_size = 64 - used;
            if (size < free_size)
            {
                memcpy(buffer_ + used, input, size);
                return kOk;
            }
            memcpy(buffer_ + used, input, free_size);
            transform(buffer_);
            input += free_size;
            size -= free_size;
        }
        while (size >= 64)
        {
            transform(input);
            input += 64;
            size -= 64;
        }
        if (size > 0)
        {
            memcpy(buffer_, input, size);
        }
        return kOk;
    }

    template<class T>
    s32 update(const T& value)
    {
        static_assert(std::is_trivially_copyable<T>::value, "T must be trivially copyable");
        static_assert(!std::is_pointer<T>::value, "pointer update is not allowed");
        return update(&value, sizeof(value));
    }

    s32 final(unsigned char* result)
    {
        if (result == nullptr)
        {
            return kErrorInvalid;
        }
        u32 used = (u32)(total_size_ & 63);
        buffer_[used++] = 0x80;
        u32 free_size = 64 - used;
        if (free_size < 8)
        {
            memset(buffer_ + used, 0, free_size);
            transform(buffer_);
            used = 0;
            free_size = 64;
        }
        memset(buffer_ + used, 0, free_size - 8);
        u64 bit_size = total_size_ << 3;
        for (u32 i = 0; i < 8; i++)
        {
            buffer_[56 + i] = (unsigned char)(bit_size >> (i * 8));
        }
        transform(buffer_);
        for (u32 i = 0; i < 4; i++)
        {
            result[i * 4] = (unsigned char)state_[i];
            result[i * 4 + 1] = (unsigned char)(state_[i] >> 8);
            result[i * 4 + 2] = (unsigned char)(state_[i] >> 16);
            result[i * 4 + 3] = (unsigned char)(state_[i] >> 24);
        }
        reset();
        return kOk;
    }

    static s32 digest(const void* data, size_t size, unsigned char* result)
    {
        if (result == nullptr)
        {
            return kErrorInvalid;
        }
        zmd5 md5_ctx;
        s32 ret = md5_ctx.update(data, size);
        if (ret != kOk)
        {
            return ret;
        }
        return md5_ctx.final(result);
    }

    static std::string to_hex(const unsigned char* result, bool uppercase = false)
    {
        if (result == nullptr)
        {
            return std::string();
        }
        static const char lower_hex[] = "0123456789abcdef";
        static const char upper_hex[] = "0123456789ABCDEF";
        const char* hex = uppercase ? upper_hex : lower_hex;
        std::string text;
        text.reserve(kDigestSize * 2);
        for (u32 i = 0; i < kDigestSize; i++)
        {
            text.push_back(hex[(result[i] >> 4) & 0x0f]);
            text.push_back(hex[result[i] & 0x0f]);
        }
        return text;
    }

    static std::string digest_hex(const void* data, size_t size, bool uppercase = false)
    {
        unsigned char result[kDigestSize];
        if (digest(data, size, result) != kOk)
        {
            return std::string();
        }
        return to_hex(result, uppercase);
    }

    static std::string digest_text_hex(const std::string& text, bool uppercase = false)
    {
        return digest_hex(text.data(), text.size(), uppercase);
    }

private:
    static u32 load_le32(const unsigned char* ptr)
    {
        return (u32)ptr[0] | ((u32)ptr[1] << 8) | ((u32)ptr[2] << 16) | ((u32)ptr[3] << 24);
    }

    static u32 round_f(u32 x, u32 y, u32 z) { return z ^ (x & (y ^ z)); }
    static u32 round_g(u32 x, u32 y, u32 z) { return y ^ (z & (x ^ y)); }
    static u32 round_h(u32 x, u32 y, u32 z) { return x ^ y ^ z; }
    static u32 round_i(u32 x, u32 y, u32 z) { return y ^ (x | ~z); }

    static void step_f(u32& a, u32 b, u32 c, u32 d, u32 x, u32 t, u32 s)
    {
        a += round_f(b, c, d) + x + t;
        a = (a << s) | (a >> (32 - s));
        a += b;
    }
    static void step_g(u32& a, u32 b, u32 c, u32 d, u32 x, u32 t, u32 s)
    {
        a += round_g(b, c, d) + x + t;
        a = (a << s) | (a >> (32 - s));
        a += b;
    }
    static void step_h(u32& a, u32 b, u32 c, u32 d, u32 x, u32 t, u32 s)
    {
        a += round_h(b, c, d) + x + t;
        a = (a << s) | (a >> (32 - s));
        a += b;
    }
    static void step_i(u32& a, u32 b, u32 c, u32 d, u32 x, u32 t, u32 s)
    {
        a += round_i(b, c, d) + x + t;
        a = (a << s) | (a >> (32 - s));
        a += b;
    }

    void transform(const unsigned char* block)
    {
        u32 x[16];
        for (u32 i = 0; i < 16; i++)
        {
            x[i] = load_le32(block + i * 4);
        }
        u32 a = state_[0];
        u32 b = state_[1];
        u32 c = state_[2];
        u32 d = state_[3];

        step_f(a, b, c, d, x[0], 0xd76aa478, 7);
        step_f(d, a, b, c, x[1], 0xe8c7b756, 12);
        step_f(c, d, a, b, x[2], 0x242070db, 17);
        step_f(b, c, d, a, x[3], 0xc1bdceee, 22);
        step_f(a, b, c, d, x[4], 0xf57c0faf, 7);
        step_f(d, a, b, c, x[5], 0x4787c62a, 12);
        step_f(c, d, a, b, x[6], 0xa8304613, 17);
        step_f(b, c, d, a, x[7], 0xfd469501, 22);
        step_f(a, b, c, d, x[8], 0x698098d8, 7);
        step_f(d, a, b, c, x[9], 0x8b44f7af, 12);
        step_f(c, d, a, b, x[10], 0xffff5bb1, 17);
        step_f(b, c, d, a, x[11], 0x895cd7be, 22);
        step_f(a, b, c, d, x[12], 0x6b901122, 7);
        step_f(d, a, b, c, x[13], 0xfd987193, 12);
        step_f(c, d, a, b, x[14], 0xa679438e, 17);
        step_f(b, c, d, a, x[15], 0x49b40821, 22);

        step_g(a, b, c, d, x[1], 0xf61e2562, 5);
        step_g(d, a, b, c, x[6], 0xc040b340, 9);
        step_g(c, d, a, b, x[11], 0x265e5a51, 14);
        step_g(b, c, d, a, x[0], 0xe9b6c7aa, 20);
        step_g(a, b, c, d, x[5], 0xd62f105d, 5);
        step_g(d, a, b, c, x[10], 0x02441453, 9);
        step_g(c, d, a, b, x[15], 0xd8a1e681, 14);
        step_g(b, c, d, a, x[4], 0xe7d3fbc8, 20);
        step_g(a, b, c, d, x[9], 0x21e1cde6, 5);
        step_g(d, a, b, c, x[14], 0xc33707d6, 9);
        step_g(c, d, a, b, x[3], 0xf4d50d87, 14);
        step_g(b, c, d, a, x[8], 0x455a14ed, 20);
        step_g(a, b, c, d, x[13], 0xa9e3e905, 5);
        step_g(d, a, b, c, x[2], 0xfcefa3f8, 9);
        step_g(c, d, a, b, x[7], 0x676f02d9, 14);
        step_g(b, c, d, a, x[12], 0x8d2a4c8a, 20);

        step_h(a, b, c, d, x[5], 0xfffa3942, 4);
        step_h(d, a, b, c, x[8], 0x8771f681, 11);
        step_h(c, d, a, b, x[11], 0x6d9d6122, 16);
        step_h(b, c, d, a, x[14], 0xfde5380c, 23);
        step_h(a, b, c, d, x[1], 0xa4beea44, 4);
        step_h(d, a, b, c, x[4], 0x4bdecfa9, 11);
        step_h(c, d, a, b, x[7], 0xf6bb4b60, 16);
        step_h(b, c, d, a, x[10], 0xbebfbc70, 23);
        step_h(a, b, c, d, x[13], 0x289b7ec6, 4);
        step_h(d, a, b, c, x[0], 0xeaa127fa, 11);
        step_h(c, d, a, b, x[3], 0xd4ef3085, 16);
        step_h(b, c, d, a, x[6], 0x04881d05, 23);
        step_h(a, b, c, d, x[9], 0xd9d4d039, 4);
        step_h(d, a, b, c, x[12], 0xe6db99e5, 11);
        step_h(c, d, a, b, x[15], 0x1fa27cf8, 16);
        step_h(b, c, d, a, x[2], 0xc4ac5665, 23);

        step_i(a, b, c, d, x[0], 0xf4292244, 6);
        step_i(d, a, b, c, x[7], 0x432aff97, 10);
        step_i(c, d, a, b, x[14], 0xab9423a7, 15);
        step_i(b, c, d, a, x[5], 0xfc93a039, 21);
        step_i(a, b, c, d, x[12], 0x655b59c3, 6);
        step_i(d, a, b, c, x[3], 0x8f0ccc92, 10);
        step_i(c, d, a, b, x[10], 0xffeff47d, 15);
        step_i(b, c, d, a, x[1], 0x85845dd1, 21);
        step_i(a, b, c, d, x[8], 0x6fa87e4f, 6);
        step_i(d, a, b, c, x[15], 0xfe2ce6e0, 10);
        step_i(c, d, a, b, x[6], 0xa3014314, 15);
        step_i(b, c, d, a, x[13], 0x4e0811a1, 21);
        step_i(a, b, c, d, x[4], 0xf7537e82, 6);
        step_i(d, a, b, c, x[11], 0xbd3af235, 10);
        step_i(c, d, a, b, x[2], 0x2ad7d2bb, 15);
        step_i(b, c, d, a, x[9], 0xeb86d391, 21);

        state_[0] += a;
        state_[1] += b;
        state_[2] += c;
        state_[3] += d;
    }

    u32 state_[4];
    u64 total_size_;
    unsigned char buffer_[64];
};


#endif
