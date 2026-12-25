/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/




#pragma once
#ifndef ZFORMATTER_H
#define ZFORMATTER_H

#include <stdint.h>
#include <stddef.h>
#include <cstddef>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <time.h>
#include <math.h>
#include <chrono>
#include <string>
#include <utility>
#include <array>
#include <vector>
#include <list>
#include <deque>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

#if defined(_MSC_VER) && !defined(__clang__)
#include <sal.h>
#endif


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


namespace zformatter_detail
{
    inline size_t append_chars(char* out, size_t pos, const char* src, size_t len)
    {
        memcpy(out + pos, src, len);
        return pos + len;
    }

    inline size_t write_u64_dec(u64 value, char* out)
    {
        char reversed[24];
        size_t count = 0;
        do
        {
            reversed[count] = (char)('0' + (value % 10));
            count++;
            value /= 10;
        } while (value != 0);
        for (size_t i = 0; i < count; i++)
        {
            out[i] = reversed[count - 1 - i];
        }
        return count;
    }

    inline size_t write_u64_hex_upper(u64 value, char* out)
    {
        static const char digits[] = "0123456789ABCDEF";
        char reversed[20];
        size_t count = 0;
        do
        {
            reversed[count] = digits[value & 0x0F];
            count++;
            value >>= 4;
        } while (value != 0);
        for (size_t i = 0; i < count; i++)
        {
            out[i] = reversed[count - 1 - i];
        }
        return count;
    }

    inline size_t write_pointer(u64 value, char* out)
    {
        out[0] = '0';
        out[1] = 'x';
        return 2 + write_u64_hex_upper(value, out + 2);
    }

    inline size_t append_u64_fixed(char* out, size_t pos, u64 value, s32 width)
    {
        char digits[24];
        size_t len = write_u64_dec(value, digits);
        size_t padding = (size_t)width > len ? (size_t)width - len : 0;
        for (size_t i = 0; i < padding; i++)
        {
            out[pos] = '0';
            pos++;
        }
        return append_chars(out, pos, digits, len);
    }

    inline size_t format_double(f64 value, char* out)
    {
        s32 fp_class = std::fpclassify(value);
        if (fp_class == FP_NAN)
        {
            return append_chars(out, 0, "nan", 3);
        }
        if (fp_class == FP_INFINITE)
        {
            if (std::signbit(value))
            {
                return append_chars(out, 0, "-inf", 4);
            }
            return append_chars(out, 0, "inf", 3);
        }
        if (fp_class == FP_ZERO)
        {
            out[0] = '0';
            return 1;
        }

        bool negative = std::signbit(value);
        f64 abs_value = negative ? -value : value;
        if (abs_value < 0.0001 || abs_value >= 1000000000000000000.0)
        {
            s32 exponent = 0;
            f64 mantissa = abs_value;
            while (mantissa >= 10.0)
            {
                mantissa /= 10.0;
                exponent++;
            }
            while (mantissa < 1.0)
            {
                mantissa *= 10.0;
                exponent--;
            }
            u64 scaled = (u64)(mantissa * 10000.0 + 0.5);
            if (scaled >= 100000ULL)
            {
                scaled = 10000ULL;
                exponent++;
            }
            size_t pos = 0;
            if (negative)
            {
                out[pos] = '-';
                pos++;
            }
            out[pos] = (char)('0' + (scaled / 10000ULL));
            pos++;
            out[pos] = '.';
            pos++;
            out[pos] = (char)('0' + ((scaled / 1000ULL) % 10ULL));
            pos++;
            out[pos] = (char)('0' + ((scaled / 100ULL) % 10ULL));
            pos++;
            out[pos] = (char)('0' + ((scaled / 10ULL) % 10ULL));
            pos++;
            out[pos] = (char)('0' + (scaled % 10ULL));
            pos++;
            out[pos] = 'e';
            pos++;
            out[pos] = exponent < 0 ? '-' : '+';
            pos++;
            u64 abs_exponent = exponent < 0 ? (u64)(-exponent) : (u64)exponent;
            if (abs_exponent < 10)
            {
                out[pos] = '0';
                pos++;
            }
            char exp_digits[16];
            size_t exp_len = write_u64_dec(abs_exponent, exp_digits);
            return append_chars(out, pos, exp_digits, exp_len);
        }

        f64 int_part_double = 0.0;
        f64 frac_part = std::modf(abs_value, &int_part_double);
        u64 int_part = (u64)int_part_double;
        u64 frac_scaled = (u64)(frac_part * 10000.0 + 0.5);
        if (frac_scaled >= 10000ULL)
        {
            int_part++;
            frac_scaled = 0;
        }
        size_t pos = 0;
        if (negative)
        {
            out[pos] = '-';
            pos++;
        }
        char digits[24];
        size_t len = write_u64_dec(int_part, digits);
        pos = append_chars(out, pos, digits, len);
        if (frac_scaled > 0)
        {
            char frac_digits[4];
            frac_digits[0] = (char)('0' + (frac_scaled / 1000ULL) % 10ULL);
            frac_digits[1] = (char)('0' + (frac_scaled / 100ULL) % 10ULL);
            frac_digits[2] = (char)('0' + (frac_scaled / 10ULL) % 10ULL);
            frac_digits[3] = (char)('0' + frac_scaled % 10ULL);
            size_t frac_len = 4;
            while (frac_len > 0 && frac_digits[frac_len - 1] == '0')
            {
                frac_len--;
            }
            if (frac_len > 0)
            {
                out[pos] = '.';
                pos++;
                pos = append_chars(out, pos, frac_digits, frac_len);
            }
        }
        return pos;
    }
}


class zformatter
{
public:
    zformatter();
    explicit zformatter(char* buffer, size_t capacity);
    zformatter(const zformatter& other);
    zformatter(zformatter&& other);
    zformatter& operator=(const zformatter& other);
    zformatter& operator=(zformatter&& other);

    bool attach(char* buffer, size_t capacity);

    char* data() { return buffer_; }
    const char* data() const { return buffer_; }
    const char* c_str() const { return buffer_ != nullptr ? buffer_ : ""; }
    std::string str() const { return std::string(c_str(), length_); }

    size_t size() const { return length_; }
    size_t capacity() const { return capacity_; }
    bool empty() const { return length_ == 0; }
    bool full() const { return buffer_ == nullptr || length_ >= capacity_ - 1; }
    bool truncated() const { return truncated_; }

    char* begin() { return buffer_; }
    char* end() { return buffer_ != nullptr ? buffer_ + length_ : nullptr; }
    const char* begin() const { return buffer_; }
    const char* end() const { return buffer_ != nullptr ? buffer_ + length_ : nullptr; }

    void clear() { if (buffer_ != nullptr) { length_ = 0; buffer_[0] = '\0'; } truncated_ = false; }

#if defined(__GNUC__) || defined(__clang__)
    bool fmt(const char* fmt_string, ...) __attribute__((format(printf, 2, 3)));
#elif defined(_MSC_VER)
    bool fmt(_Printf_format_string_ const char* fmt_string, ...);
#else
    bool fmt(const char* fmt_string, ...);
#endif

    bool write_str(const char* str);
    bool write_block(const void* data, size_t len);
    bool write_char(char ch, size_t repeat = 1);
    bool write_indent(s32 count);
    bool write_hyphen(s32 count);

    bool write_number(u64 number, s32 wide = 0);
    bool write_number(s64 number, s32 wide = 0);
    bool write_human_count(s64 count);
    bool write_human_time(s64 ns);
    bool write_human_mem(s64 bytes);
    bool write_percent(f64 ratio);
    bool write_date(s64 timestamp, s32 millisecond = 0);
    bool write_date_ms(s64 date_ms);
    bool write_now_date();
    bool write_hex_text(const void* data, size_t len);
    bool write_bin_text(const void* data, size_t len);

    zformatter& operator<<(bool value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(char value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(signed char value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(u8 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(s16 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(u16 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(s32 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(u32 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(s64 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(u64 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(f32 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(f64 value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(const char* value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(const std::string& value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(std::nullptr_t value) { stream_value(value, 0); return *this; }
    zformatter& operator<<(const void* value) { stream_value(value, 0); return *this; }

    template<class _Ty1, class _Ty2>
    zformatter& operator<<(const std::pair<_Ty1, _Ty2>& value) { stream_value(value, 0); return *this; }

    template<class _Elem, class _Alloc>
    zformatter& operator<<(const std::vector<_Elem, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Elem, class _Alloc>
    zformatter& operator<<(const std::list<_Elem, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Elem, class _Alloc>
    zformatter& operator<<(const std::deque<_Elem, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Key, class _Ty, class _Compare, class _Alloc>
    zformatter& operator<<(const std::map<_Key, _Ty, _Compare, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Key, class _Compare, class _Alloc>
    zformatter& operator<<(const std::set<_Key, _Compare, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Key, class _Ty, class _Hash, class _KeyEqual, class _Alloc>
    zformatter& operator<<(const std::unordered_map<_Key, _Ty, _Hash, _KeyEqual, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Key, class _Hash, class _KeyEqual, class _Alloc>
    zformatter& operator<<(const std::unordered_set<_Key, _Hash, _KeyEqual, _Alloc>& value) { stream_value(value, 0); return *this; }

    template<class _Ty, size_t _Size>
    zformatter& operator<<(const std::array<_Ty, _Size>& value) { stream_value(value, 0); return *this; }

protected:
    char* buffer_;
    size_t capacity_;
    size_t length_;
    bool truncated_;

    void copy_from(const zformatter& other);
    bool fmt_unchecked(const char* fmt_string, ...);

private:
    enum
    {
        kMaxStreamElements = 5,
        kMaxStreamDepth = 5
    };

    bool fmt_va(const char* fmt_string, va_list args);
    bool append_bytes(const char* data, size_t len);

    bool stream_value(bool value, s32) { return append_bytes(value ? "true" : "false", value ? 4 : 5); }
    bool stream_value(char value, s32) { return write_char(value); }
    bool stream_value(signed char value, s32) { return write_number((s64)value); }
    bool stream_value(u8 value, s32) { return write_number((u64)value); }
    bool stream_value(s16 value, s32) { return write_number((s64)value); }
    bool stream_value(u16 value, s32) { return write_number((u64)value); }
    bool stream_value(s32 value, s32) { return write_number((s64)value); }
    bool stream_value(u32 value, s32) { return write_number((u64)value); }
    bool stream_value(s64 value, s32) { return write_number(value); }
    bool stream_value(u64 value, s32) { return write_number(value); }
    bool stream_value(f32 value, s32) { char out[64]; size_t len = zformatter_detail::format_double((f64)value, out); return append_bytes(out, len); }
    bool stream_value(f64 value, s32) { char out[64]; size_t len = zformatter_detail::format_double(value, out); return append_bytes(out, len); }
    bool stream_value(const char* value, s32) { if (value == nullptr) { return append_bytes("null", 4); } return append_bytes(value, strlen(value)); }
    bool stream_value(const std::string& value, s32) { return append_bytes(value.data(), value.size()); }
    bool stream_value(std::nullptr_t, s32) { return append_bytes("null", 4); }
    bool stream_value(const void* value, s32) { if (value == nullptr) { return append_bytes("null", 4); } char out[32]; size_t len = zformatter_detail::write_pointer((u64)(uintptr_t)value, out); return append_bytes(out, len); }

    template<class _Ty1, class _Ty2>
    bool stream_value(const std::pair<_Ty1, _Ty2>& value, s32 depth);

    template<class _Elem, class _Alloc>
    bool stream_value(const std::vector<_Elem, _Alloc>& value, s32 depth);

    template<class _Elem, class _Alloc>
    bool stream_value(const std::list<_Elem, _Alloc>& value, s32 depth);

    template<class _Elem, class _Alloc>
    bool stream_value(const std::deque<_Elem, _Alloc>& value, s32 depth);

    template<class _Key, class _Ty, class _Compare, class _Alloc>
    bool stream_value(const std::map<_Key, _Ty, _Compare, _Alloc>& value, s32 depth);

    template<class _Key, class _Compare, class _Alloc>
    bool stream_value(const std::set<_Key, _Compare, _Alloc>& value, s32 depth);

    template<class _Key, class _Ty, class _Hash, class _KeyEqual, class _Alloc>
    bool stream_value(const std::unordered_map<_Key, _Ty, _Hash, _KeyEqual, _Alloc>& value, s32 depth);

    template<class _Key, class _Hash, class _KeyEqual, class _Alloc>
    bool stream_value(const std::unordered_set<_Key, _Hash, _KeyEqual, _Alloc>& value, s32 depth);

    template<class _Ty, size_t _Size>
    bool stream_value(const std::array<_Ty, _Size>& value, s32 depth);

    template<class _Container>
    bool stream_container(const _Container& value, const char* prefix, s32 depth);
};


template<size_t BuffSize>
class zformatter_static : public zformatter
{
    static_assert(BuffSize > 0, "BuffSize must be greater than zero");
public:
    zformatter_static()
        : zformatter()
    {
        attach(buffer_, BuffSize);
    }

    template<class... Args>
    explicit zformatter_static(const char* fmt_string, Args&&... args)
        : zformatter()
    {
        attach(buffer_, BuffSize);
        fmt_unchecked(fmt_string, std::forward<Args>(args)...);
    }

    zformatter_static(const zformatter_static& other)
        : zformatter()
    {
        attach(buffer_, BuffSize);
        copy_from(other);
    }

    zformatter_static(zformatter_static&& other)
        : zformatter()
    {
        attach(buffer_, BuffSize);
        copy_from(other);
        other.clear();
    }

    zformatter_static& operator=(const zformatter_static& other)
    {
        if (this != &other)
        {
            copy_from(other);
        }
        return *this;
    }

    zformatter_static& operator=(zformatter_static&& other)
    {
        if (this != &other)
        {
            copy_from(other);
            other.clear();
        }
        return *this;
    }

private:
    char buffer_[BuffSize];
};


inline zformatter::zformatter()
    : buffer_(nullptr), capacity_(0), length_(0), truncated_(false)
{
}

inline zformatter::zformatter(char* buffer, size_t capacity)
    : buffer_(nullptr), capacity_(0), length_(0), truncated_(false)
{
    attach(buffer, capacity);
}

inline zformatter::zformatter(const zformatter& other)
    : buffer_(other.buffer_), capacity_(other.capacity_), length_(other.length_), truncated_(other.truncated_)
{
}

inline zformatter::zformatter(zformatter&& other)
    : buffer_(other.buffer_), capacity_(other.capacity_), length_(other.length_), truncated_(other.truncated_)
{
    other.buffer_ = nullptr;
    other.capacity_ = 0;
    other.length_ = 0;
    other.truncated_ = false;
}

inline zformatter& zformatter::operator=(const zformatter& other)
{
    if (this != &other)
    {
        buffer_ = other.buffer_;
        capacity_ = other.capacity_;
        length_ = other.length_;
        truncated_ = other.truncated_;
    }
    return *this;
}

inline zformatter& zformatter::operator=(zformatter&& other)
{
    if (this != &other)
    {
        buffer_ = other.buffer_;
        capacity_ = other.capacity_;
        length_ = other.length_;
        truncated_ = other.truncated_;
        other.buffer_ = nullptr;
        other.capacity_ = 0;
        other.length_ = 0;
        other.truncated_ = false;
    }
    return *this;
}

inline bool zformatter::attach(char* buffer, size_t capacity)
{
    if (buffer == nullptr || capacity == 0)
    {
        buffer_ = nullptr;
        capacity_ = 0;
        length_ = 0;
        truncated_ = false;
        return false;
    }
    buffer_ = buffer;
    capacity_ = capacity;
    length_ = 0;
    truncated_ = false;
    buffer_[0] = '\0';
    return true;
}

inline bool zformatter::append_bytes(const char* data, size_t len)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (len == 0)
    {
        return true;
    }
    if (data == nullptr)
    {
        return false;
    }
    size_t remaining = capacity_ - 1 - length_;
    if (len <= remaining)
    {
        memcpy(buffer_ + length_, data, len);
        length_ += len;
        buffer_[length_] = '\0';
        return true;
    }
    memcpy(buffer_ + length_, data, remaining);
    length_ = capacity_ - 1;
    buffer_[length_] = '\0';
    truncated_ = true;
    return false;
}

inline bool zformatter::fmt_va(const char* fmt_string, va_list args)
{
    if (buffer_ == nullptr || fmt_string == nullptr)
    {
        return false;
    }
    size_t remaining = capacity_ - 1 - length_;
    s32 result = vsnprintf(buffer_ + length_, remaining + 1, fmt_string, args);
    if (result < 0)
    {
        buffer_[length_] = '\0';
        return false;
    }
    size_t written = (size_t)result;
    if (written <= remaining)
    {
        length_ += written;
        buffer_[length_] = '\0';
        return true;
    }
    length_ = capacity_ - 1;
    buffer_[length_] = '\0';
    truncated_ = true;
    return false;
}

inline bool zformatter::fmt(const char* fmt_string, ...)
{
    va_list args;
    va_start(args, fmt_string);
    bool result = fmt_va(fmt_string, args);
    va_end(args);
    return result;
}

inline bool zformatter::fmt_unchecked(const char* fmt_string, ...)
{
    va_list args;
    va_start(args, fmt_string);
    bool result = fmt_va(fmt_string, args);
    va_end(args);
    return result;
}

inline bool zformatter::write_str(const char* str)
{
    if (buffer_ == nullptr || str == nullptr)
    {
        return false;
    }
    return append_bytes(str, strlen(str));
}

inline bool zformatter::write_block(const void* data, size_t len)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (len == 0)
    {
        return true;
    }
    if (data == nullptr)
    {
        return false;
    }
    return append_bytes((const char*)data, len);
}

inline bool zformatter::write_char(char ch, size_t repeat)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (repeat == 0)
    {
        return true;
    }
    size_t remaining = capacity_ - 1 - length_;
    size_t write_len = repeat <= remaining ? repeat : remaining;
    if (write_len > 0)
    {
        memset(buffer_ + length_, (u8)ch, write_len);
        length_ += write_len;
        buffer_[length_] = '\0';
    }
    if (write_len == repeat)
    {
        return true;
    }
    truncated_ = true;
    return false;
}

inline bool zformatter::write_indent(s32 count)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (count <= 0)
    {
        return true;
    }
    return write_char(' ', (size_t)count);
}

inline bool zformatter::write_hyphen(s32 count)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (count <= 0)
    {
        return true;
    }
    return write_char('-', (size_t)count);
}

inline bool zformatter::write_number(u64 number, s32 wide)
{
    char digits[24];
    size_t digits_len = zformatter_detail::write_u64_dec(number, digits);
    size_t width = wide > 0 ? (size_t)wide : 0;
    size_t padding = width > digits_len ? width - digits_len : 0;
    if (padding <= 64)
    {
        char out[96];
        size_t pos = 0;
        for (size_t i = 0; i < padding; i++)
        {
            out[pos] = '0';
            pos++;
        }
        pos = zformatter_detail::append_chars(out, pos, digits, digits_len);
        return append_bytes(out, pos);
    }
    bool result = true;
    result = write_char('0', padding) && result;
    result = append_bytes(digits, digits_len) && result;
    return result;
}

inline bool zformatter::write_number(s64 number, s32 wide)
{
    bool negative = number < 0;
    u64 magnitude = negative
        ? (0ULL - (u64)number)
        : (u64)number;
    char digits[24];
    size_t digits_len = zformatter_detail::write_u64_dec(magnitude, digits);
    size_t sign_len = negative ? 1 : 0;
    size_t total_len = digits_len + sign_len;
    size_t width = wide > 0 ? (size_t)wide : 0;
    size_t padding = width > total_len ? width - total_len : 0;
    if (padding <= 64)
    {
        char out[96];
        size_t pos = 0;
        if (negative)
        {
            out[pos] = '-';
            pos++;
        }
        for (size_t i = 0; i < padding; i++)
        {
            out[pos] = '0';
            pos++;
        }
        pos = zformatter_detail::append_chars(out, pos, digits, digits_len);
        return append_bytes(out, pos);
    }
    bool result = true;
    if (negative)
    {
        result = write_char('-') && result;
    }
    result = write_char('0', padding) && result;
    result = append_bytes(digits, digits_len) && result;
    return result;
}

inline bool zformatter::write_human_count(s64 count)
{
    bool negative = count < 0;
    u64 magnitude = negative
        ? (0ULL - (u64)count)
        : (u64)count;
    char reversed[24];
    size_t digits_len = 0;
    do
    {
        reversed[digits_len] = (char)('0' + (magnitude % 10));
        digits_len++;
        magnitude /= 10;
    } while (magnitude != 0);
    char out[40];
    size_t pos = 0;
    if (negative)
    {
        out[pos] = '-';
        pos++;
    }
    for (size_t i = digits_len; i > 0; i--)
    {
        out[pos] = reversed[i - 1];
        pos++;
        size_t left = i - 1;
        if (left > 0 && (left % 3) == 0)
        {
            out[pos] = ',';
            pos++;
        }
    }
    return append_bytes(out, pos);
}

inline bool zformatter::write_human_time(s64 ns)
{
    if (ns < 0)
    {
        return append_bytes("invalid", 7);
    }
    u64 value = (u64)ns;
    char out[64];
    size_t pos = 0;
    if (value < 1000ULL)
    {
        char digits[24];
        size_t len = zformatter_detail::write_u64_dec(value, digits);
        pos = zformatter_detail::append_chars(out, pos, digits, len);
        pos = zformatter_detail::append_chars(out, pos, "ns", 2);
        return append_bytes(out, pos);
    }
    u64 scale = 1000ULL;
    u64 frac_divisor = 1ULL;
    const char* suffix = "us";
    if (value >= 1000000000ULL)
    {
        scale = 1000000000ULL;
        frac_divisor = 1000000ULL;
        suffix = "s";
    }
    else if (value >= 1000000ULL)
    {
        scale = 1000000ULL;
        frac_divisor = 1000ULL;
        suffix = "ms";
    }
    u64 whole = value / scale;
    u64 fraction = (value / frac_divisor) % 1000ULL;
    char digits[24];
    size_t len = zformatter_detail::write_u64_dec(whole, digits);
    pos = zformatter_detail::append_chars(out, pos, digits, len);
    out[pos] = '.';
    pos++;
    out[pos] = (char)('0' + (fraction / 100ULL) % 10ULL);
    pos++;
    out[pos] = (char)('0' + (fraction / 10ULL) % 10ULL);
    pos++;
    out[pos] = (char)('0' + fraction % 10ULL);
    pos++;
    size_t suffix_len = strlen(suffix);
    pos = zformatter_detail::append_chars(out, pos, suffix, suffix_len);
    return append_bytes(out, pos);
}

inline bool zformatter::write_human_mem(s64 bytes)
{
    bool negative = bytes < 0;
    u64 magnitude = negative
        ? (0ULL - (u64)bytes)
        : (u64)bytes;
    char out[64];
    size_t pos = 0;
    if (negative)
    {
        out[pos] = '-';
        pos++;
    }
    if (magnitude < 1024ULL)
    {
        char digits[24];
        size_t len = zformatter_detail::write_u64_dec(magnitude, digits);
        pos = zformatter_detail::append_chars(out, pos, digits, len);
        out[pos] = 'B';
        pos++;
        return append_bytes(out, pos);
    }
    u64 whole = 0;
    u64 fraction = 0;
    char unit = 'K';
    if (magnitude >= 1024ULL * 1024ULL * 1024ULL)
    {
        whole = magnitude / (1024ULL * 1024ULL * 1024ULL);
        fraction = ((magnitude / (1024ULL * 1024ULL)) % 1024ULL) * 1000ULL / 1024ULL;
        unit = 'G';
    }
    else if (magnitude >= 1024ULL * 1024ULL)
    {
        whole = magnitude / (1024ULL * 1024ULL);
        fraction = ((magnitude / 1024ULL) % 1024ULL) * 1000ULL / 1024ULL;
        unit = 'M';
    }
    else
    {
        whole = magnitude / 1024ULL;
        fraction = (magnitude % 1024ULL) * 1000ULL / 1024ULL;
        unit = 'K';
    }
    char digits[24];
    size_t len = zformatter_detail::write_u64_dec(whole, digits);
    pos = zformatter_detail::append_chars(out, pos, digits, len);
    out[pos] = '.';
    pos++;
    out[pos] = (char)('0' + (fraction / 100ULL) % 10ULL);
    pos++;
    out[pos] = (char)('0' + (fraction / 10ULL) % 10ULL);
    pos++;
    out[pos] = (char)('0' + fraction % 10ULL);
    pos++;
    out[pos] = unit;
    pos++;
    return append_bytes(out, pos);
}

inline bool zformatter::write_percent(f64 ratio)
{
    char out[64];
    size_t len = zformatter_detail::format_double(ratio * 100.0, out);
    out[len] = '%';
    len++;
    return append_bytes(out, len);
}

inline bool zformatter::write_date(s64 timestamp, s32 millisecond)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (millisecond > 999)
    {
        millisecond = 999;
    }
    if (millisecond < 0)
    {
        millisecond = 0;
    }
    time_t time_value = (time_t)timestamp;
    struct tm tm_value;
#if defined(_WIN32) || defined(WIN32)
    if (localtime_s(&tm_value, &time_value) != 0)
    {
        return false;
    }
#else
    if (localtime_r(&time_value, &tm_value) == nullptr)
    {
        return false;
    }
#endif
    char out[64];
    size_t pos = 0;
    out[pos] = '[';
    pos++;
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_year + 1900ULL, 4);
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_mon + 1ULL, 2);
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_mday, 2);
    out[pos] = ' ';
    pos++;
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_hour, 2);
    out[pos] = ':';
    pos++;
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_min, 2);
    out[pos] = ':';
    pos++;
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)tm_value.tm_sec, 2);
    out[pos] = '.';
    pos++;
    pos = zformatter_detail::append_u64_fixed(out, pos, (u64)millisecond, 3);
    out[pos] = ']';
    pos++;
    return append_bytes(out, pos);
}

inline bool zformatter::write_date_ms(s64 date_ms)
{
    s64 seconds = date_ms / 1000;
    s64 milliseconds = date_ms % 1000;
    if (milliseconds < 0)
    {
        milliseconds += 1000;
        seconds -= 1;
    }
    return write_date(seconds, (s32)milliseconds);
}

inline bool zformatter::write_now_date()
{
    s64 now_ms = (s64)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    return write_date_ms(now_ms);
}

inline bool zformatter::write_hex_text(const void* data, size_t len)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (len == 0)
    {
        return true;
    }
    if (data == nullptr)
    {
        return false;
    }
    static const char hex_digits[] = "0123456789ABCDEF";
    const u8* bytes = (const u8*)data;
    size_t offset = 0;
    while (offset < len)
    {
        size_t row_len = len - offset;
        if (row_len > 16)
        {
            row_len = 16;
        }
        char line[160];
        u64 address = (u64)(uintptr_t)(bytes + offset);
        size_t pos = zformatter_detail::write_pointer(address, line);
        pos = zformatter_detail::append_chars(line, pos, ": ", 2);
        for (size_t i = 0; i < 16; i++)
        {
            if (i < row_len)
            {
                u8 value = bytes[offset + i];
                line[pos] = hex_digits[(value >> 4) & 0x0F];
                pos++;
                line[pos] = hex_digits[value & 0x0F];
                pos++;
            }
            else
            {
                line[pos] = ' ';
                pos++;
                line[pos] = ' ';
                pos++;
            }
            if (i < 15)
            {
                line[pos] = ' ';
                pos++;
            }
        }
        line[pos] = ' ';
        pos++;
        line[pos] = ' ';
        pos++;
        line[pos] = '|';
        pos++;
        for (size_t i = 0; i < 16; i++)
        {
            if (i < row_len)
            {
                u8 value = bytes[offset + i];
                line[pos] = (value >= 0x20 && value <= 0x7E) ? (char)value : '.';
            }
            else
            {
                line[pos] = ' ';
            }
            pos++;
        }
        line[pos] = '|';
        pos++;
        line[pos] = '\n';
        pos++;
        if (!append_bytes(line, pos))
        {
            return false;
        }
        offset += row_len;
    }
    return true;
}

inline bool zformatter::write_bin_text(const void* data, size_t len)
{
    if (buffer_ == nullptr)
    {
        return false;
    }
    if (len == 0)
    {
        return true;
    }
    if (data == nullptr)
    {
        return false;
    }
    const u8* bytes = (const u8*)data;
    size_t offset = 0;
    while (offset < len)
    {
        size_t row_len = len - offset;
        if (row_len > 8)
        {
            row_len = 8;
        }
        char line[160];
        u64 address = (u64)(uintptr_t)(bytes + offset);
        size_t pos = zformatter_detail::write_pointer(address, line);
        pos = zformatter_detail::append_chars(line, pos, ": ", 2);
        for (size_t i = 0; i < 8; i++)
        {
            if (i < row_len)
            {
                u8 value = bytes[offset + i];
                for (s32 bit = 7; bit >= 0; bit--)
                {
                    line[pos] = ((value >> bit) & 1U) ? '1' : '0';
                    pos++;
                }
            }
            else
            {
                for (s32 bit = 0; bit < 8; bit++)
                {
                    line[pos] = ' ';
                    pos++;
                }
            }
            if (i < 7)
            {
                line[pos] = ' ';
                pos++;
            }
        }
        line[pos] = '\n';
        pos++;
        if (!append_bytes(line, pos))
        {
            return false;
        }
        offset += row_len;
    }
    return true;
}

inline void zformatter::copy_from(const zformatter& other)
{
    if (buffer_ == nullptr)
    {
        return;
    }
    truncated_ = other.truncated_;
    size_t copy_len = other.buffer_ != nullptr ? other.length_ : 0;
    if (copy_len > capacity_ - 1)
    {
        copy_len = capacity_ - 1;
        truncated_ = true;
    }
    if (copy_len > 0)
    {
        memcpy(buffer_, other.buffer_, copy_len);
    }
    length_ = copy_len;
    buffer_[length_] = '\0';
}

template<class _Ty1, class _Ty2>
bool zformatter::stream_value(const std::pair<_Ty1, _Ty2>& value, s32 depth)
{
    if (depth >= kMaxStreamDepth)
    {
        return append_bytes("...", 3);
    }
    bool result = true;
    result = append_bytes("<", 1) && result;
    result = stream_value(value.first, depth + 1) && result;
    result = append_bytes(":", 1) && result;
    result = stream_value(value.second, depth + 1) && result;
    result = append_bytes(">", 1) && result;
    return result;
}

template<class _Container>
bool zformatter::stream_container(const _Container& value, const char* prefix, s32 depth)
{
    if (depth >= kMaxStreamDepth)
    {
        return append_bytes("...", 3);
    }
    bool result = true;
    result = append_bytes(prefix, strlen(prefix)) && result;
    result = append_bytes("(", 1) && result;
    result = write_number((u64)value.size()) && result;
    result = append_bytes(")[", 2) && result;
    size_t count = 0;
    typename _Container::const_iterator iter = value.begin();
    typename _Container::const_iterator iter_end = value.end();
    for (; iter != iter_end; ++iter)
    {
        if (count >= (size_t)kMaxStreamElements)
        {
            result = append_bytes(", ...", 5) && result;
            break;
        }
        if (count > 0)
        {
            result = append_bytes(", ", 2) && result;
        }
        result = stream_value(*iter, depth + 1) && result;
        count++;
    }
    result = append_bytes("]", 1) && result;
    return result;
}

template<class _Elem, class _Alloc>
bool zformatter::stream_value(const std::vector<_Elem, _Alloc>& value, s32 depth)
{
    return stream_container(value, "vector:", depth);
}

template<class _Elem, class _Alloc>
bool zformatter::stream_value(const std::list<_Elem, _Alloc>& value, s32 depth)
{
    return stream_container(value, "list:", depth);
}

template<class _Elem, class _Alloc>
bool zformatter::stream_value(const std::deque<_Elem, _Alloc>& value, s32 depth)
{
    return stream_container(value, "deque:", depth);
}

template<class _Key, class _Ty, class _Compare, class _Alloc>
bool zformatter::stream_value(const std::map<_Key, _Ty, _Compare, _Alloc>& value, s32 depth)
{
    return stream_container(value, "map:", depth);
}

template<class _Key, class _Compare, class _Alloc>
bool zformatter::stream_value(const std::set<_Key, _Compare, _Alloc>& value, s32 depth)
{
    return stream_container(value, "set:", depth);
}

template<class _Key, class _Ty, class _Hash, class _KeyEqual, class _Alloc>
bool zformatter::stream_value(const std::unordered_map<_Key, _Ty, _Hash, _KeyEqual, _Alloc>& value, s32 depth)
{
    return stream_container(value, "unordered_map:", depth);
}

template<class _Key, class _Hash, class _KeyEqual, class _Alloc>
bool zformatter::stream_value(const std::unordered_set<_Key, _Hash, _KeyEqual, _Alloc>& value, s32 depth)
{
    return stream_container(value, "unordered_set:", depth);
}

template<class _Ty, size_t _Size>
bool zformatter::stream_value(const std::array<_Ty, _Size>& value, s32 depth)
{
    return stream_container(value, "array:", depth);
}


#endif
