/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
* Derived from fn-log RingBuffer at fn-log/src/include/fn_data.h
*/




#pragma once
#ifndef ZRING_BUFFER_H
#define ZRING_BUFFER_H

#include <stdint.h>
#include <stddef.h>
#include <atomic>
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
class zring_buffer
{
    static_assert(_Capacity > 1, "capacity must larger than 1");

    enum : s32
    {
        kSlotFree = 0,
        kSlotHold = 1,
        kSlotReady = 2,
    };

    struct slot_type
    {
        std::atomic<s32> mark_;
        T data_;
        slot_type() : mark_(kSlotFree), data_() {}
    };

    struct alignas(64) index_line
    {
        std::atomic<u32> value_;
        index_line() : value_(0) {}
    };

public:
    static constexpr u32 kCapacity = _Capacity;
    static constexpr s32 kOk = 0;
    static constexpr s32 kErrorFull = -1;
    static constexpr s32 kErrorEmpty = -2;
    static constexpr s32 kErrorInvalid = -3;

    zring_buffer() = default;
    zring_buffer(const zring_buffer&) = delete;
    zring_buffer& operator=(const zring_buffer&) = delete;
    zring_buffer(zring_buffer&&) = delete;
    zring_buffer& operator=(zring_buffer&&) = delete;

    s32 reset()
    {
        for (u32 index = 0; index < kCapacity; index++)
        {
            slots_[index].mark_.store(kSlotFree, std::memory_order_relaxed);
        }
        hold_index_.value_.store(0, std::memory_order_relaxed);
        write_index_.value_.store(0, std::memory_order_relaxed);
        proc_index_.value_.store(0, std::memory_order_relaxed);
        read_index_.value_.store(0, std::memory_order_relaxed);
        return kOk;
    }

    s32 hold(u32& index, T*& item)
    {
        item = nullptr;
        while (true)
        {
            u32 old_index = hold_index_.value_.load(std::memory_order_acquire);
            u32 next_index = next(old_index);
            if (next_index == read_index_.value_.load(std::memory_order_acquire))
            {
                return kErrorFull;
            }
            if (hold_index_.value_.compare_exchange_strong(old_index, next_index))
            {
                slots_[old_index].mark_.store(kSlotHold, std::memory_order_release);
                index = old_index;
                item = &slots_[old_index].data_;
                return kOk;
            }
        }
    }

    s32 push(u32 index)
    {
        if (index >= kCapacity)
        {
            return kErrorInvalid;
        }
        s32 expected = kSlotHold;
        if (!slots_[index].mark_.compare_exchange_strong(expected, kSlotReady, std::memory_order_acq_rel))
        {
            return kErrorInvalid;
        }
        while (true)
        {
            u32 old_index = write_index_.value_.load(std::memory_order_acquire);
            u32 next_index = next(old_index);
            if (old_index == hold_index_.value_.load(std::memory_order_acquire))
            {
                break;
            }
            if (slots_[old_index].mark_.load(std::memory_order_acquire) != kSlotReady)
            {
                break;
            }
            if (write_index_.value_.compare_exchange_strong(old_index, next_index))
            {
                continue;
            }
        }
        return kOk;
    }

    s32 proc(u32& index, T*& item)
    {
        item = nullptr;
        while (true)
        {
            u32 old_index = proc_index_.value_.load(std::memory_order_acquire);
            if (old_index == write_index_.value_.load(std::memory_order_acquire))
            {
                return kErrorEmpty;
            }
            u32 next_index = next(old_index);
            if (proc_index_.value_.compare_exchange_strong(old_index, next_index))
            {
                index = old_index;
                item = &slots_[old_index].data_;
                return kOk;
            }
        }
    }

    s32 finish(u32 index)
    {
        if (index >= kCapacity)
        {
            return kErrorInvalid;
        }
        s32 expected = kSlotReady;
        if (!slots_[index].mark_.compare_exchange_strong(expected, kSlotFree, std::memory_order_acq_rel))
        {
            return kErrorInvalid;
        }
        while (true)
        {
            u32 old_index = read_index_.value_.load(std::memory_order_acquire);
            u32 next_index = next(old_index);
            if (old_index == proc_index_.value_.load(std::memory_order_acquire))
            {
                break;
            }
            if (slots_[old_index].mark_.load(std::memory_order_acquire) != kSlotFree)
            {
                break;
            }
            if (read_index_.value_.compare_exchange_strong(old_index, next_index))
            {
                continue;
            }
        }
        return kOk;
    }

    u32 size() const
    {
        u32 write_index = write_index_.value_.load(std::memory_order_acquire);
        u32 read_index = read_index_.value_.load(std::memory_order_acquire);
        if (write_index >= read_index)
        {
            return write_index - read_index;
        }
        return write_index + kCapacity - read_index;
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

    index_line hold_index_;
    index_line write_index_;
    index_line proc_index_;
    index_line read_index_;
    slot_type slots_[kCapacity];
};


#endif
