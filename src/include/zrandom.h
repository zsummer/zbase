/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
* Random utilities redesigned from mds src/base/random.h and random.cpp.
*/




#pragma once
#ifndef ZRANDOM_H
#define ZRANDOM_H

#include <stdint.h>
#include <stddef.h>
#include <limits>
#include <cmath>
#include <random>
#include <utility>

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


class zrandom
{
public:
    zrandom()
    {
        std::random_device device;
        u64 seed_value = ((u64)device() << 32) | (u64)device();
        seed(seed_value);
    }

    explicit zrandom(u64 seed_value)
    {
        seed(seed_value);
    }
    zrandom(const zrandom& other)
        : state_(other.state_)
        , increment_(other.increment_)
    {
    }
    zrandom& operator=(const zrandom& other)
    {
        if (this != &other)
        {
            state_ = other.state_;
            increment_ = other.increment_;
        }
        return *this;
    }

    void seed(u64 seed_value)
    {
        state_ = 0;
        increment_ = (0xda3e39cb94b95bdbULL << 1) | 1;
        next_u32();
        state_ += seed_value;
        next_u32();
    }

    u32 next_u32()
    {
        u64 old_state = state_;
        state_ = old_state * 6364136223846793005ULL + increment_;
        u32 xor_shifted = (u32)(((old_state >> 18) ^ old_state) >> 27);
        u32 rot = (u32)(old_state >> 59);
        return (xor_shifted >> rot) | (xor_shifted << ((0 - rot) & 31));
    }

    u64 next_u64()
    {
        u64 high = next_u32();
        u64 low = next_u32();
        return (high << 32) | low;
    }

    u32 range(u32 min_value, u32 max_value)
    {
        if (min_value == max_value)
        {
            return min_value;
        }
        if (min_value > max_value)
        {
            std::swap(min_value, max_value);
        }
        u64 span = (u64)max_value - (u64)min_value + 1;
        return (u32)(min_value + next_below(span));
    }

    s32 range(s32 min_value, s32 max_value)
    {
        if (min_value == max_value)
        {
            return min_value;
        }
        if (min_value > max_value)
        {
            std::swap(min_value, max_value);
        }
        u64 span = (u64)((s64)max_value - (s64)min_value) + 1;
        return (s32)((s64)min_value + (s64)next_below(span));
    }

    double next_double()
    {
        return (double)(next_u64() >> 11) * (1.0 / 9007199254740992.0);
    }

    float next_float()
    {
        return (float)(next_u32() >> 8) * (1.0f / 16777216.0f);
    }

    double uniform_double(double min_value, double max_value)
    {
        if (min_value == max_value)
        {
            return min_value;
        }
        if (min_value > max_value)
        {
            std::swap(min_value, max_value);
        }
        double value = min_value + (max_value - min_value) * next_double();
        if (value >= max_value)
        {
            value = std::nextafter(max_value, min_value);
        }
        return value;
    }

    float uniform_float(float min_value, float max_value)
    {
        if (min_value == max_value)
        {
            return min_value;
        }
        if (min_value > max_value)
        {
            std::swap(min_value, max_value);
        }
        float value = min_value + (max_value - min_value) * next_float();
        if (value >= max_value)
        {
            value = std::nextafter(max_value, min_value);
        }
        return value;
    }

    bool chance(u32 numerator, u32 denominator)
    {
        if (numerator == 0 || denominator == 0)
        {
            return false;
        }
        if (numerator >= denominator)
        {
            return true;
        }
        return next_below(denominator) < numerator;
    }

    s32 pick_weighted(const u32* weights, u32 count)
    {
        if (weights == nullptr || count == 0)
        {
            return -1;
        }
        u64 total_weight = 0;
        for (u32 i = 0; i < count; i++)
        {
            total_weight += weights[i];
        }
        if (total_weight == 0)
        {
            return -1;
        }
        u64 target = next_below(total_weight);
        u64 accumulated = 0;
        for (u32 i = 0; i < count; i++)
        {
            accumulated += weights[i];
            if (target < accumulated)
            {
                return (s32)i;
            }
        }
        return -1;
    }

private:
    u64 next_below(u64 bound)
    {
        if (bound <= 1)
        {
            return 0;
        }
        if (bound <= 0x100000000ULL)
        {
            u64 threshold = 0x100000000ULL % bound;
            u32 value = 0;
            do
            {
                value = next_u32();
            } while (value < threshold);
            return (u64)value % bound;
        }
        u64 threshold = ((u64)0 - bound) % bound;
        u64 value = 0;
        do
        {
            value = next_u64();
        } while (value < threshold);
        return value % bound;
    }

    u64 state_;
    u64 increment_;
};


#endif
