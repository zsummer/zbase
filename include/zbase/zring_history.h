/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/




#pragma once
#ifndef ZRING_HISTORY_H
#define ZRING_HISTORY_H

#include <stdint.h>
#include <stddef.h>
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


template<class T, u32 _Capacity>
class zring_history
{
    static_assert(_Capacity > 0, "capacity must larger than 0");

public:
    static constexpr u32 kCapacity = _Capacity;
    static constexpr s32 kOk = 0;
    static constexpr s32 kErrorInvalid = -3;

    zring_history() : write_index_(0), count_(0) {}
    zring_history(const zring_history&) = delete;
    zring_history& operator=(const zring_history&) = delete;
    zring_history(zring_history&&) = delete;
    zring_history& operator=(zring_history&&) = delete;

    s32 reset()
    {
        write_index_ = 0;
        count_ = 0;
        return kOk;
    }

    s32 push(const T& value)
    {
        slots_[write_index_] = value;
        write_index_ = next(write_index_);
        if (count_ < kCapacity)
        {
            count_++;
        }
        return kOk;
    }

    s32 copy_latest(T* output, u32 output_capacity, u32& output_count) const
    {
        output_count = 0;
        if (output == nullptr && output_capacity > 0)
        {
            return kErrorInvalid;
        }
        u32 copy_count = count_ < output_capacity ? count_ : output_capacity;
        u32 start_index = write_index_ >= copy_count ? write_index_ - copy_count : write_index_ + kCapacity - copy_count;
        u32 slot_index = start_index;
        for (u32 i = 0; i < copy_count; i++)
        {
            output[i] = slots_[slot_index];
            slot_index = next(slot_index);
        }
        output_count = copy_count;
        return kOk;
    }

    u32 size() const
    {
        return count_;
    }

private:
    u32 next(u32 index) const
    {
        u32 next_index = index + 1;
        if (next_index == kCapacity)
        {
            return 0;
        }
        return next_index;
    }

    u32 write_index_;
    u32 count_;
    T slots_[kCapacity];
};


#endif
