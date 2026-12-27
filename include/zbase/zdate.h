/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
* Date and time utilities redesigned from mds src/base/datetime.h and datetime.cpp.
*/




#pragma once
#ifndef ZDATE_H
#define ZDATE_H

#include <stdint.h>
#include <stddef.h>
#include <string>
#include <string.h>
#include <chrono>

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


class zdate
{
public:
    static constexpr s64 kSecondsPerMinute = 60;
    static constexpr s64 kSecondsPerHour = 3600;
    static constexpr s64 kSecondsPerDay = 86400;
    static constexpr s64 kSecondsPerWeek = 604800;
    static constexpr s32 kErrorInvalid = -1;
    static constexpr s32 kErrorBufferSmall = -2;

    struct tz_rule
    {
        typedef s64 (*offset_fn)(s64 timestamp_sec, void* ctx);

        offset_fn offset_at;
        void* ctx;
        s64 fixed_offset_sec;

        tz_rule() : offset_at(nullptr), ctx(nullptr), fixed_offset_sec(0) {}
        explicit tz_rule(s64 offset_sec) : offset_at(nullptr), ctx(nullptr), fixed_offset_sec(offset_sec) {}
        tz_rule(offset_fn fn, void* user_ctx) : offset_at(fn), ctx(user_ctx), fixed_offset_sec(0) {}

        s64 offset(s64 timestamp_sec) const
        {
            return offset_at != nullptr ? offset_at(timestamp_sec, ctx) : fixed_offset_sec;
        }
    };

    struct civil
    {
        s32 year;
        s32 month;
        s32 day;
        s32 hour;
        s32 minute;
        s32 second;
        s32 day_of_year;
    };

    enum class weekday : s32
    {
        monday = 0,
        tuesday = 1,
        wednesday = 2,
        thursday = 3,
        friday = 4,
        saturday = 5,
        sunday = 6,
    };

    static bool is_leap_year(s32 year);
    static s32 days_in_month(s32 year, s32 month);
    static bool timestamp_from_civil(s32 year, s32 month, s32 day,
                                     s32 hour, s32 minute, s32 second,
                                     s64 tz_offset_sec, s64& timestamp_sec);
    static bool timestamp_from_civil(s32 year, s32 month, s32 day,
                                     s32 hour, s32 minute, s32 second,
                                     const tz_rule& tz, s64& timestamp_sec);
    static civil to_civil(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static civil to_civil(s64 timestamp_sec, const tz_rule& tz);
    static weekday get_weekday(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static weekday get_weekday(s64 timestamp_sec, const tz_rule& tz);

    static s64 hour_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 day_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 week_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 month_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 quarter_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 year_start(s64 timestamp_sec, s64 tz_offset_sec = 0);
    static s64 days_between(s64 from_timestamp_sec, s64 to_timestamp_sec, s64 tz_offset_sec = 0);

    static s64 now_sec();
    static s64 now_ms();
    static s64 now_us();
    static s64 now_ns();
    static s64 steady_sec();
    static s64 steady_ms();
    static s64 steady_us();
    static s64 steady_ns();

    static s32 format_to(char* buffer, size_t buffer_size, s64 timestamp_sec,
                         const char* format_text = "%Y-%m-%d %H:%M:%S",
                         s64 tz_offset_sec = 0);
    static s32 format_to(char* buffer, size_t buffer_size, s64 timestamp_sec,
                         const char* format_text, const tz_rule& tz);
    static std::string format(s64 timestamp_sec,
                              const char* format_text = "%Y-%m-%d %H:%M:%S",
                              s64 tz_offset_sec = 0);
    static std::string format(s64 timestamp_sec,
                              const std::string& format_text,
                              s64 tz_offset_sec = 0);
    static std::string format(s64 timestamp_sec,
                              const char* format_text,
                              const tz_rule& tz);
    static std::string format(s64 timestamp_sec,
                              const std::string& format_text,
                              const tz_rule& tz);
    static bool parse(const char* text, s64& out_timestamp_sec);
    static bool parse(const char* text, const char* format_text, s64 tz_offset_sec, s64& out_timestamp_sec);
    static bool parse(const char* text, const char* format_text, const tz_rule& tz, s64& out_timestamp_sec);
    static bool parse(const std::string& text, s64& out_timestamp_sec);
    static bool parse(const std::string& text, const std::string& format_text, s64 tz_offset_sec, s64& out_timestamp_sec);
    static bool parse(const std::string& text, const std::string& format_text, const tz_rule& tz, s64& out_timestamp_sec);

private:
    struct parse_state
    {
        const char* text;
        size_t length;
        size_t pos;
        s32 year;
        s32 month;
        s32 day;
        s32 hour;
        s32 minute;
        s32 second;
        s64 tz_offset_sec;
        bool has_explicit_offset;
        bool has_epoch;
        s64 epoch_sec;
    };

    static bool parse_impl(const char* text, const char* format_text, s64 tz_offset_sec,
                           const tz_rule* tz, s64& out_timestamp_sec);
    static bool resolve_local_with_rule(const tz_rule& tz, s64 local_sec, s64& out_timestamp_sec);
    static bool parse_read_digits(parse_state& state, u32 min_digits, u32 max_digits, s64& value);
    static bool parse_read_signed_digits(parse_state& state, s64& value);
    static bool parse_expect_char(parse_state& state, char expected);
    static bool parse_tz_offset(parse_state& state, s64& tz_offset_sec);
    static bool append_char_to(char*& ptr, const char* end, char value);
    static bool append_dec_to(char*& ptr, const char* end, s64 value, u32 width);
    static bool append_tz_offset_to(char*& ptr, const char* end, s64 tz_offset_sec);
    static s64 floor_div(s64 a, s64 b);
    static s64 days_from_civil(s32 year, s32 month, s32 day);
    static void civil_from_days(s64 days, s32& year, s32& month, s32& day);
};


inline bool zdate::is_leap_year(s32 year)
{
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

inline s32 zdate::days_in_month(s32 year, s32 month)
{
    static const s32 kDays[12] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    if (month < 1 || month > 12)
    {
        return 0;
    }
    if (month == 2 && is_leap_year(year))
    {
        return 29;
    }
    return kDays[month - 1];
}

inline bool zdate::timestamp_from_civil(s32 year, s32 month, s32 day,
                                        s32 hour, s32 minute, s32 second,
                                        s64 tz_offset_sec, s64& timestamp_sec)
{
    if (year < 1 || year > 9999)
    {
        return false;
    }
    if (month < 1 || month > 12)
    {
        return false;
    }
    if (day < 1 || day > days_in_month(year, month))
    {
        return false;
    }
    if (hour < 0 || hour > 23)
    {
        return false;
    }
    if (minute < 0 || minute > 59)
    {
        return false;
    }
    if (second < 0 || second > 59)
    {
        return false;
    }
    s64 days = days_from_civil(year, month, day);
    timestamp_sec = days * kSecondsPerDay + hour * kSecondsPerHour + minute * kSecondsPerMinute + second - tz_offset_sec;
    return true;
}

inline zdate::civil zdate::to_civil(s64 timestamp_sec, s64 tz_offset_sec)
{
    s64 local_sec = timestamp_sec + tz_offset_sec;
    s64 days = floor_div(local_sec, kSecondsPerDay);
    s64 second_of_day = local_sec - days * kSecondsPerDay;
    civil result;
    result.hour = (s32)(second_of_day / kSecondsPerHour);
    result.minute = (s32)((second_of_day % kSecondsPerHour) / kSecondsPerMinute);
    result.second = (s32)(second_of_day % kSecondsPerMinute);
    civil_from_days(days, result.year, result.month, result.day);
    result.day_of_year = (s32)(days - days_from_civil(result.year, 1, 1) + 1);
    return result;
}

inline zdate::weekday zdate::get_weekday(s64 timestamp_sec, s64 tz_offset_sec)
{
    s64 days = floor_div(timestamp_sec + tz_offset_sec, kSecondsPerDay);
    s64 index = ((days % 7) + 7 + 3) % 7;
    return (weekday)index;
}

inline bool zdate::timestamp_from_civil(s32 year, s32 month, s32 day,
                                        s32 hour, s32 minute, s32 second,
                                        const tz_rule& tz, s64& timestamp_sec)
{
    s64 local_sec = 0;
    if (!timestamp_from_civil(year, month, day, hour, minute, second, 0, local_sec))
    {
        return false;
    }
    return resolve_local_with_rule(tz, local_sec, timestamp_sec);
}

inline zdate::civil zdate::to_civil(s64 timestamp_sec, const tz_rule& tz)
{
    return to_civil(timestamp_sec, tz.offset(timestamp_sec));
}

inline zdate::weekday zdate::get_weekday(s64 timestamp_sec, const tz_rule& tz)
{
    return get_weekday(timestamp_sec, tz.offset(timestamp_sec));
}

inline bool zdate::resolve_local_with_rule(const tz_rule& tz, s64 local_sec, s64& out_timestamp_sec)
{
    s64 offsets[5];
    offsets[0] = tz.offset(local_sec);
    offsets[1] = tz.offset(local_sec - kSecondsPerDay);
    offsets[2] = tz.offset(local_sec + kSecondsPerDay);
    offsets[3] = tz.offset(local_sec - 2 * kSecondsPerDay);
    offsets[4] = tz.offset(local_sec + 2 * kSecondsPerDay);

    bool found = false;
    s64 resolved = 0;
    for (u32 i = 0; i < 5; i++)
    {
        s64 candidate = local_sec - offsets[i];
        if (candidate + tz.offset(candidate) != local_sec)
        {
            continue;
        }
        if (found && candidate != resolved)
        {
            return false;
        }
        found = true;
        resolved = candidate;
    }
    if (!found)
    {
        return false;
    }
    out_timestamp_sec = resolved;
    return true;
}

inline s64 zdate::hour_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    s64 local_sec = timestamp_sec + tz_offset_sec;
    return floor_div(local_sec, kSecondsPerHour) * kSecondsPerHour - tz_offset_sec;
}

inline s64 zdate::day_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    s64 local_sec = timestamp_sec + tz_offset_sec;
    return floor_div(local_sec, kSecondsPerDay) * kSecondsPerDay - tz_offset_sec;
}

inline s64 zdate::week_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    s64 local_sec = timestamp_sec + tz_offset_sec;
    s64 days = floor_div(local_sec, kSecondsPerDay);
    s64 weekday_index = ((days % 7) + 7 + 3) % 7;
    return (days - weekday_index) * kSecondsPerDay - tz_offset_sec;
}

inline s64 zdate::month_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    civil fields = to_civil(timestamp_sec, tz_offset_sec);
    s64 days = days_from_civil(fields.year, fields.month, 1);
    return days * kSecondsPerDay - tz_offset_sec;
}

inline s64 zdate::quarter_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    civil fields = to_civil(timestamp_sec, tz_offset_sec);
    s32 month = ((fields.month - 1) / 3) * 3 + 1;
    s64 days = days_from_civil(fields.year, month, 1);
    return days * kSecondsPerDay - tz_offset_sec;
}

inline s64 zdate::year_start(s64 timestamp_sec, s64 tz_offset_sec)
{
    civil fields = to_civil(timestamp_sec, tz_offset_sec);
    s64 days = days_from_civil(fields.year, 1, 1);
    return days * kSecondsPerDay - tz_offset_sec;
}

inline s64 zdate::days_between(s64 from_timestamp_sec, s64 to_timestamp_sec, s64 tz_offset_sec)
{
    return (day_start(to_timestamp_sec, tz_offset_sec) - day_start(from_timestamp_sec, tz_offset_sec)) / kSecondsPerDay;
}

inline s64 zdate::now_sec()
{
    return now_ns() / 1000000000LL;
}

inline s64 zdate::now_ms()
{
    return now_ns() / 1000000LL;
}

inline s64 zdate::now_us()
{
    return now_ns() / 1000LL;
}

inline s64 zdate::now_ns()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

inline s64 zdate::steady_sec()
{
    return steady_ns() / 1000000000LL;
}

inline s64 zdate::steady_ms()
{
    return steady_ns() / 1000000LL;
}

inline s64 zdate::steady_us()
{
    return steady_ns() / 1000LL;
}

inline s64 zdate::steady_ns()
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

inline s32 zdate::format_to(char* buffer, size_t buffer_size, s64 timestamp_sec,
                             const char* format_text, s64 tz_offset_sec)
{
    if (buffer == nullptr || buffer_size == 0 || format_text == nullptr)
    {
        return kErrorInvalid;
    }
    civil fields = to_civil(timestamp_sec, tz_offset_sec);
    s64 weekday_index = (s64)get_weekday(timestamp_sec, tz_offset_sec);
    char* ptr = buffer;
    const char* end = buffer + buffer_size - 1;
    for (size_t i = 0; format_text[i] != '\0'; i++)
    {
        char ch = format_text[i];
        if (ch != '%' || format_text[i + 1] == '\0')
        {
            if (ptr >= end)
            {
                buffer[0] = '\0';
                return kErrorBufferSmall;
            }
            *ptr++ = ch;
            continue;
        }
        char token = format_text[++i];
        bool ok = true;
        switch (token)
        {
        case 'Y':
            ok = append_dec_to(ptr, end, fields.year, 4);
            break;
        case 'y':
            ok = append_dec_to(ptr, end, ((fields.year % 100) + 100) % 100, 2);
            break;
        case 'm':
            ok = append_dec_to(ptr, end, fields.month, 2);
            break;
        case 'd':
            ok = append_dec_to(ptr, end, fields.day, 2);
            break;
        case 'H':
            ok = append_dec_to(ptr, end, fields.hour, 2);
            break;
        case 'M':
            ok = append_dec_to(ptr, end, fields.minute, 2);
            break;
        case 'S':
            ok = append_dec_to(ptr, end, fields.second, 2);
            break;
        case 'j':
            ok = append_dec_to(ptr, end, fields.day_of_year, 3);
            break;
        case 'u':
            ok = append_dec_to(ptr, end, weekday_index + 1, 0);
            break;
        case 'w':
            ok = append_dec_to(ptr, end, (weekday_index + 1) % 7, 0);
            break;
        case 's':
            ok = append_dec_to(ptr, end, timestamp_sec, 0);
            break;
        case 'z':
            ok = append_tz_offset_to(ptr, end, tz_offset_sec);
            break;
        case 'T':
            ok = append_dec_to(ptr, end, fields.hour, 2);
            if (ok)
            {
                ok = append_char_to(ptr, end, ':');
            }
            if (ok)
            {
                ok = append_dec_to(ptr, end, fields.minute, 2);
            }
            if (ok)
            {
                ok = append_char_to(ptr, end, ':');
            }
            if (ok)
            {
                ok = append_dec_to(ptr, end, fields.second, 2);
            }
            break;
        case 'F':
            ok = append_dec_to(ptr, end, fields.year, 4);
            if (ok)
            {
                ok = append_char_to(ptr, end, '-');
            }
            if (ok)
            {
                ok = append_dec_to(ptr, end, fields.month, 2);
            }
            if (ok)
            {
                ok = append_char_to(ptr, end, '-');
            }
            if (ok)
            {
                ok = append_dec_to(ptr, end, fields.day, 2);
            }
            break;
        case '%':
            ok = append_char_to(ptr, end, '%');
            break;
        default:
            ok = append_char_to(ptr, end, '%');
            if (ok)
            {
                ok = append_char_to(ptr, end, token);
            }
            break;
        }
        if (!ok)
        {
            buffer[0] = '\0';
            return kErrorBufferSmall;
        }
    }
    *ptr = '\0';
    return (s32)(ptr - buffer);
}

inline std::string zdate::format(s64 timestamp_sec,
                                 const char* format_text,
                                 s64 tz_offset_sec)
{
    if (format_text == nullptr)
    {
        return std::string();
    }
    char stack_buffer[256];
    s32 length = format_to(stack_buffer, sizeof(stack_buffer), timestamp_sec, format_text, tz_offset_sec);
    if (length >= 0)
    {
        return std::string(stack_buffer, (size_t)length);
    }
    if (length != kErrorBufferSmall)
    {
        return std::string();
    }
    std::string result(512, '\0');
    while (true)
    {
        length = format_to(&result[0], result.size(), timestamp_sec, format_text, tz_offset_sec);
        if (length >= 0)
        {
            result.resize((size_t)length);
            return result;
        }
        if (length != kErrorBufferSmall)
        {
            return std::string();
        }
        if (result.size() >= 65536)
        {
            return std::string();
        }
        result.resize(result.size() * 2);
    }
}

inline std::string zdate::format(s64 timestamp_sec,
                                 const std::string& format_text,
                                 s64 tz_offset_sec)
{
    return format(timestamp_sec, format_text.c_str(), tz_offset_sec);
}

inline s32 zdate::format_to(char* buffer, size_t buffer_size, s64 timestamp_sec,
                            const char* format_text, const tz_rule& tz)
{
    return format_to(buffer, buffer_size, timestamp_sec, format_text, tz.offset(timestamp_sec));
}

inline std::string zdate::format(s64 timestamp_sec,
                                 const char* format_text,
                                 const tz_rule& tz)
{
    return format(timestamp_sec, format_text, tz.offset(timestamp_sec));
}

inline std::string zdate::format(s64 timestamp_sec,
                                 const std::string& format_text,
                                 const tz_rule& tz)
{
    return format(timestamp_sec, format_text.c_str(), tz.offset(timestamp_sec));
}

inline bool zdate::parse(const char* text, s64& out_timestamp_sec)
{
    return parse_impl(text, "%Y-%m-%d %H:%M:%S", 0, nullptr, out_timestamp_sec);
}

inline bool zdate::parse(const char* text, const char* format_text, s64 tz_offset_sec, s64& out_timestamp_sec)
{
    return parse_impl(text, format_text, tz_offset_sec, nullptr, out_timestamp_sec);
}

inline bool zdate::parse(const char* text, const char* format_text, const tz_rule& tz, s64& out_timestamp_sec)
{
    return parse_impl(text, format_text, 0, &tz, out_timestamp_sec);
}

inline bool zdate::parse(const std::string& text, s64& out_timestamp_sec)
{
    return parse_impl(text.c_str(), "%Y-%m-%d %H:%M:%S", 0, nullptr, out_timestamp_sec);
}

inline bool zdate::parse(const std::string& text, const std::string& format_text, s64 tz_offset_sec, s64& out_timestamp_sec)
{
    return parse_impl(text.c_str(), format_text.c_str(), tz_offset_sec, nullptr, out_timestamp_sec);
}

inline bool zdate::parse(const std::string& text, const std::string& format_text, const tz_rule& tz, s64& out_timestamp_sec)
{
    return parse_impl(text.c_str(), format_text.c_str(), 0, &tz, out_timestamp_sec);
}

inline bool zdate::parse_impl(const char* text, const char* format_text, s64 tz_offset_sec,
                              const tz_rule* tz, s64& out_timestamp_sec)
{
    parse_state state;
    state.text = text;
    state.length = strlen(text);
    state.pos = 0;
    state.year = 1970;
    state.month = 1;
    state.day = 1;
    state.hour = 0;
    state.minute = 0;
    state.second = 0;
    state.tz_offset_sec = tz_offset_sec;
    state.has_explicit_offset = false;
    state.has_epoch = false;
    state.epoch_sec = 0;

    for (size_t i = 0; format_text[i] != '\0'; i++)
    {
        char ch = format_text[i];
        if (ch != '%')
        {
            if (!parse_expect_char(state, ch))
            {
                return false;
            }
            continue;
        }
        if (format_text[i + 1] == '\0')
        {
            return false;
        }
        char token = format_text[++i];
        s64 value = 0;
        switch (token)
        {
        case 'Y':
            if (!parse_read_digits(state, 4, 4, value)) return false;
            state.year = (s32)value;
            break;
        case 'y':
            if (!parse_read_digits(state, 2, 2, value)) return false;
            state.year = value >= 69 ? 1900 + (s32)value : 2000 + (s32)value;
            break;
        case 'm':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.month = (s32)value;
            break;
        case 'd':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.day = (s32)value;
            break;
        case 'H':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.hour = (s32)value;
            break;
        case 'M':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.minute = (s32)value;
            break;
        case 'S':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.second = (s32)value;
            break;
        case 'T':
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.hour = (s32)value;
            if (!parse_expect_char(state, ':')) return false;
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.minute = (s32)value;
            if (!parse_expect_char(state, ':')) return false;
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.second = (s32)value;
            break;
        case 'F':
            if (!parse_read_digits(state, 4, 4, value)) return false;
            state.year = (s32)value;
            if (!parse_expect_char(state, '-')) return false;
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.month = (s32)value;
            if (!parse_expect_char(state, '-')) return false;
            if (!parse_read_digits(state, 1, 2, value)) return false;
            state.day = (s32)value;
            break;
        case 'z':
            if (!parse_tz_offset(state, state.tz_offset_sec)) return false;
            state.has_explicit_offset = true;
            break;
        case 's':
            if (!parse_read_signed_digits(state, state.epoch_sec)) return false;
            state.has_epoch = true;
            break;
        case '%':
            if (!parse_expect_char(state, '%')) return false;
            break;
        default:
            return false;
        }
    }
    if (state.pos != state.length)
    {
        return false;
    }
    if (state.has_epoch)
    {
        out_timestamp_sec = state.epoch_sec;
        return true;
    }
    if (!state.has_explicit_offset && tz != nullptr)
    {
        s64 local_sec = 0;
        if (!timestamp_from_civil(state.year, state.month, state.day,
                                  state.hour, state.minute, state.second,
                                  0, local_sec))
        {
            return false;
        }
        return resolve_local_with_rule(*tz, local_sec, out_timestamp_sec);
    }
    return timestamp_from_civil(state.year, state.month, state.day,
                               state.hour, state.minute, state.second,
                               state.tz_offset_sec, out_timestamp_sec);
}

inline bool zdate::parse_read_digits(parse_state& state, u32 min_digits, u32 max_digits, s64& value)
{
    size_t start = state.pos;
    s64 v = 0;
    const char* text = state.text;
    while (state.pos < state.length && (u32)(state.pos - start) < max_digits &&
           text[state.pos] >= '0' && text[state.pos] <= '9')
    {
        v = v * 10 + (text[state.pos] - '0');
        state.pos++;
    }
    if ((u32)(state.pos - start) < min_digits)
    {
        return false;
    }
    value = v;
    return true;
}

inline bool zdate::parse_read_signed_digits(parse_state& state, s64& value)
{
    const char* text = state.text;
    bool negative = false;
    if (state.pos < state.length && (text[state.pos] == '-' || text[state.pos] == '+'))
    {
        negative = text[state.pos] == '-';
        state.pos++;
    }
    size_t start = state.pos;
    s64 v = 0;
    while (state.pos < state.length && text[state.pos] >= '0' && text[state.pos] <= '9')
    {
        v = v * 10 + (text[state.pos] - '0');
        state.pos++;
    }
    if (state.pos == start)
    {
        return false;
    }
    value = negative ? -v : v;
    return true;
}

inline bool zdate::parse_expect_char(parse_state& state, char expected)
{
    const char* text = state.text;
    if (state.pos >= state.length || text[state.pos] != expected)
    {
        return false;
    }
    state.pos++;
    return true;
}

inline bool zdate::parse_tz_offset(parse_state& state, s64& tz_offset_sec)
{
    const char* text = state.text;
    if (state.pos >= state.length)
    {
        return false;
    }
    if (text[state.pos] == 'Z')
    {
        state.pos++;
        tz_offset_sec = 0;
        return true;
    }
    s64 sign = 1;
    if (text[state.pos] == '+')
    {
        state.pos++;
    }
    else if (text[state.pos] == '-')
    {
        sign = -1;
        state.pos++;
    }
    else
    {
        return false;
    }
    s64 offset_hour = 0;
    s64 offset_minute = 0;
    if (!parse_read_digits(state, 2, 2, offset_hour))
    {
        return false;
    }
    if (state.pos < state.length && text[state.pos] == ':')
    {
        state.pos++;
    }
    if (!parse_read_digits(state, 2, 2, offset_minute))
    {
        return false;
    }
    if (offset_hour > 23 || offset_minute > 59)
    {
        return false;
    }
    tz_offset_sec = sign * (offset_hour * kSecondsPerHour + offset_minute * kSecondsPerMinute);
    return true;
}

inline bool zdate::append_char_to(char*& ptr, const char* end, char value)
{
    if (ptr >= end)
    {
        return false;
    }
    *ptr++ = value;
    return true;
}

inline bool zdate::append_dec_to(char*& ptr, const char* end, s64 value, u32 width)
{
    static const char kDecLut[] =
        "00010203040506070809"
        "10111213141516171819"
        "20212223242526272829"
        "30313233343536373839"
        "40414243444546474849"
        "50515253545556575859"
        "60616263646566676869"
        "70717273747576777879"
        "80818283848586878889"
        "90919293949596979899";
    char buf[32];
    u32 pos = (u32)sizeof(buf);
    bool negative = value < 0;
    u64 magnitude = negative ? (u64)(-(value + 1)) + 1 : (u64)value;
    do
    {
        u64 next = magnitude / 100;
        u32 rem = (u32)(magnitude % 100);
        pos -= 2;
        buf[pos] = kDecLut[rem * 2];
        buf[pos + 1] = kDecLut[rem * 2 + 1];
        magnitude = next;
    } while (magnitude != 0);
    if (buf[pos] == '0')
    {
        pos++;
    }
    u32 digits = (u32)sizeof(buf) - pos;
    u32 sign_width = negative ? 1 : 0;
    u32 pad = width > digits + sign_width ? width - digits - sign_width : 0;
    u32 total = sign_width + pad + digits;
    if (ptr + total > end)
    {
        return false;
    }
    if (negative)
    {
        *ptr++ = '-';
    }
    while (pad > 0)
    {
        *ptr++ = '0';
        pad--;
    }
    memcpy(ptr, buf + pos, digits);
    ptr += digits;
    return true;
}

inline bool zdate::append_tz_offset_to(char*& ptr, const char* end, s64 tz_offset_sec)
{
    char sign = '+';
    s64 offset = tz_offset_sec;
    if (offset < 0)
    {
        sign = '-';
        offset = -offset;
    }
    if (!append_char_to(ptr, end, sign))
    {
        return false;
    }
    if (!append_dec_to(ptr, end, offset / kSecondsPerHour, 2))
    {
        return false;
    }
    return append_dec_to(ptr, end, (offset % kSecondsPerHour) / kSecondsPerMinute, 2);
}

inline s64 zdate::floor_div(s64 a, s64 b)
{
    s64 q = a / b;
    s64 r = a % b;
    if (r != 0 && ((r < 0) != (b < 0)))
    {
        q--;
    }
    return q;
}

inline s64 zdate::days_from_civil(s32 year, s32 month, s32 day)
{
    s64 y = year;
    y -= month <= 2 ? 1 : 0;
    s64 era = (y >= 0 ? y : y - 399) / 400;
    u32 yoe = (u32)(y - era * 400);
    u32 month_index = (u32)(month + (month > 2 ? -3 : 9));
    u32 doy = (153 * month_index + 2) / 5 + (u32)day - 1;
    u32 doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (s64)doe - 719468;
}

inline void zdate::civil_from_days(s64 days, s32& year, s32& month, s32& day)
{
    s64 z = days + 719468;
    s64 era = (z >= 0 ? z : z - 146096) / 146097;
    u32 doe = (u32)(z - era * 146097);
    u32 yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    s64 y = (s64)yoe + era * 400;
    u32 doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    u32 month_index = (5 * doy + 2) / 153;
    s32 d = (s32)(doy - (153 * month_index + 2) / 5 + 1);
    s32 m = (s32)month_index + (month_index < 10 ? 3 : -9);
    year = (s32)(y + (m <= 2 ? 1 : 0));
    month = m;
    day = d;
}


#endif
