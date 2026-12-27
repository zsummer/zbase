/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include "test_common.h"
#include "zdate.h"


s32 test_calendar()
{
    ASSERT_TEST(zdate::is_leap_year(2000));
    ASSERT_TEST(!zdate::is_leap_year(1900));
    ASSERT_TEST(zdate::is_leap_year(2024));
    ASSERT_TEST(!zdate::is_leap_year(2023));
    ASSERT_TEST(zdate::days_in_month(2024, 2) == 29);
    ASSERT_TEST(zdate::days_in_month(2023, 2) == 28);
    ASSERT_TEST(zdate::days_in_month(2023, 4) == 30);
    ASSERT_TEST(zdate::days_in_month(2023, 13) == 0);

    s64 timestamp = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(1970, 1, 1, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(timestamp == 0);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 12, 34, 56, 0, timestamp));
    zdate::civil fields = zdate::to_civil(timestamp);
    ASSERT_TEST(fields.year == 2024);
    ASSERT_TEST(fields.month == 2);
    ASSERT_TEST(fields.day == 29);
    ASSERT_TEST(fields.hour == 12);
    ASSERT_TEST(fields.minute == 34);
    ASSERT_TEST(fields.second == 56);
    ASSERT_TEST(fields.day_of_year == 60);

    ASSERT_TEST(zdate::timestamp_from_civil(1969, 12, 31, 23, 59, 59, 0, timestamp));
    ASSERT_TEST(timestamp == -1);
    fields = zdate::to_civil(-1);
    ASSERT_TEST(fields.year == 1969);
    ASSERT_TEST(fields.month == 12);
    ASSERT_TEST(fields.day == 31);
    ASSERT_TEST(fields.hour == 23);
    ASSERT_TEST(fields.minute == 59);
    ASSERT_TEST(fields.second == 59);

    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 2, 29, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 13, 1, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 1, 0, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 1, 1, 24, 0, 0, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 1, 1, 0, 60, 0, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(2023, 1, 1, 0, 0, 60, 0, timestamp));
    ASSERT_TEST(!zdate::timestamp_from_civil(0, 1, 1, 0, 0, 0, 0, timestamp));
    return 0;
}

s32 test_weekday_and_starts()
{
    s64 timestamp = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(1970, 1, 1, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(zdate::get_weekday(timestamp) == zdate::weekday::thursday);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 1, 1, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(zdate::get_weekday(timestamp) == zdate::weekday::monday);
    ASSERT_TEST(zdate::timestamp_from_civil(2023, 12, 31, 0, 0, 0, 0, timestamp));
    ASSERT_TEST(zdate::get_weekday(timestamp) == zdate::weekday::sunday);

    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 12, 34, 56, 0, timestamp));
    s64 day_ts = zdate::day_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 0, 0, 0, 0, day_ts));
    s64 hour_ts = zdate::hour_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 12, 0, 0, 0, hour_ts));
    s64 week_ts = zdate::week_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 26, 0, 0, 0, 0, week_ts));
    s64 month_ts = zdate::month_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 1, 0, 0, 0, 0, month_ts));
    s64 quarter_ts = zdate::quarter_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 1, 1, 0, 0, 0, 0, quarter_ts));
    s64 year_ts = zdate::year_start(timestamp);
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 1, 1, 0, 0, 0, 0, year_ts));

    ASSERT_TEST(zdate::day_start(-1) == -zdate::kSecondsPerDay);
    ASSERT_TEST(zdate::days_between(day_ts, timestamp) == 0);
    ASSERT_TEST(zdate::days_between(day_ts - zdate::kSecondsPerDay * 2, timestamp) == 2);

    s64 tz_local = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 1, 1, 8, 30, 0, 8 * 3600, tz_local));
    ASSERT_TEST(zdate::hour_start(tz_local, 8 * 3600) == tz_local - 30 * 60);
    ASSERT_TEST(zdate::day_start(tz_local, 8 * 3600) == tz_local - 8 * 3600 - 30 * 60);
    zdate::civil local_fields = zdate::to_civil(tz_local, 8 * 3600);
    ASSERT_TEST(local_fields.year == 2024);
    ASSERT_TEST(local_fields.month == 1);
    ASSERT_TEST(local_fields.day == 1);
    ASSERT_TEST(local_fields.hour == 8);
    ASSERT_TEST(local_fields.minute == 30);
    return 0;
}

s32 test_format_parse()
{
    s64 timestamp = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 12, 34, 56, 0, timestamp));
    ASSERT_TEST(zdate::format(timestamp) == "2024-02-29 12:34:56");
    ASSERT_TEST(zdate::format(timestamp, "%F %T %j %u %w") == "2024-02-29 12:34:56 060 4 4");
    ASSERT_TEST(zdate::format(timestamp, "%y %m %d %H %M %S") == "24 02 29 12 34 56");
    ASSERT_TEST(zdate::format(timestamp, "%s") == std::to_string(timestamp));
    ASSERT_TEST(zdate::format(timestamp, "%Y-%m-%d %H:%M:%S %z") == "2024-02-29 12:34:56 +0000");
    ASSERT_TEST(zdate::format(timestamp, "%Y-%m-%d %H:%M:%S %z", 8 * 3600) == "2024-02-29 20:34:56 +0800");
    ASSERT_TEST(zdate::format(timestamp, "%% %f") == "% %f");
    ASSERT_TEST(zdate::format(timestamp, "abc%" ) == "abc%");

    s64 parsed = 0;
    ASSERT_TEST(zdate::parse("2024-02-29 12:34:56", parsed));
    ASSERT_TEST(parsed == timestamp);
    ASSERT_TEST(!zdate::parse("2024-02-29T12:34:56", "%F%c%c%T", 0, parsed));
    ASSERT_TEST(zdate::parse("2024-02-29 12:34:56", "%F %T", 0, parsed));
    ASSERT_TEST(parsed == timestamp);
    ASSERT_TEST(zdate::parse("2024-02-29T12:34:56+0800", "%FT%T%z", 0, parsed));
    ASSERT_TEST(zdate::format(parsed, "%F %T %z", 8 * 3600) == "2024-02-29 12:34:56 +0800");
    ASSERT_TEST(zdate::parse("2024-02-29T12:34:56+08:00", "%FT%T%z", 0, parsed));
    ASSERT_TEST(zdate::format(parsed, "%F %T %z", 8 * 3600) == "2024-02-29 12:34:56 +0800");
    ASSERT_TEST(zdate::parse("2024-02-29T12:34:56Z", "%FT%T%z", 0, parsed));
    ASSERT_TEST(parsed == timestamp);
    ASSERT_TEST(zdate::parse("08:00:00", "%H:%M:%S", 0, parsed));
    ASSERT_TEST(parsed == 8 * 3600);
    ASSERT_TEST(zdate::parse("1700000000", "%s", 0, parsed));
    ASSERT_TEST(parsed == 1700000000);
    ASSERT_TEST(zdate::parse("-1", "%s", 0, parsed));
    ASSERT_TEST(parsed == -1);
    ASSERT_TEST(zdate::parse("99-01-01", "%y-%m-%d", 0, parsed));
    ASSERT_TEST(zdate::to_civil(parsed).year == 1999);
    ASSERT_TEST(zdate::parse("24-01-01", "%y-%m-%d", 0, parsed));
    ASSERT_TEST(zdate::to_civil(parsed).year == 2024);

    ASSERT_TEST(!zdate::parse("2023-02-29 00:00:00", parsed));
    ASSERT_TEST(!zdate::parse("2024-02-29 12:34:56 tail", parsed));
    ASSERT_TEST(!zdate::parse("2024-02-29 12:34:56", "%F %T %z", 0, parsed));
    ASSERT_TEST(zdate::parse("20240229", "%Y%m%d", 0, parsed));
    ASSERT_TEST(zdate::format(parsed, "%F") == "2024-02-29");
    ASSERT_TEST(!zdate::parse("2024-02-29", "%F %Q", 0, parsed));

    std::string format_text = "%F %T";
    std::string text_value = "2024-02-29 12:34:56";
    ASSERT_TEST(zdate::format(timestamp, format_text) == "2024-02-29 12:34:56");
    ASSERT_TEST(zdate::parse(text_value, format_text, 0, parsed));
    ASSERT_TEST(parsed == timestamp);

    char buffer[64] = {0};
    s32 written = zdate::format_to(buffer, sizeof(buffer), timestamp, "%F %T %z", 8 * 3600);
    ASSERT_TEST(written == 25);
    ASSERT_TEST(std::string(buffer) == "2024-02-29 20:34:56 +0800");

    char exact_buffer[20] = {0};
    written = zdate::format_to(exact_buffer, sizeof(exact_buffer), timestamp);
    ASSERT_TEST(written == 19);
    ASSERT_TEST(std::string(exact_buffer) == "2024-02-29 12:34:56");

    char small_buffer[5] = {'x', 'x', 'x', 'x', 'x'};
    written = zdate::format_to(small_buffer, sizeof(small_buffer), timestamp);
    ASSERT_TEST(written == zdate::kErrorBufferSmall);
    ASSERT_TEST(small_buffer[0] == '\0');
    ASSERT_TEST(zdate::format_to(nullptr, 0, timestamp) == zdate::kErrorInvalid);
    ASSERT_TEST(zdate::format_to(buffer, sizeof(buffer), timestamp, nullptr) == zdate::kErrorInvalid);

    std::string long_format;
    for (u32 i = 0; i < 300; i++)
    {
        long_format.push_back('x');
    }
    ASSERT_TEST(zdate::format(timestamp, long_format) == long_format);
    std::string long_buffer(400, 'x');
    ASSERT_TEST(zdate::format_to(&long_buffer[0], long_buffer.size(), timestamp, long_format.c_str()) == 300);
    long_buffer.resize(300);
    ASSERT_TEST(long_buffer == long_format);
    return 0;
}


static s64 g_rule_dst_start = 0;
static s64 g_rule_dst_end = 0;

static s64 test_dst_offset(s64 timestamp_sec, void* ctx)
{
    (void)ctx;
    return (timestamp_sec >= g_rule_dst_start && timestamp_sec < g_rule_dst_end) ? 2 * 3600 : 3600;
}

s32 test_tz_rule()
{
    s64 timestamp = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 2, 29, 12, 34, 56, 0, timestamp));

    zdate::tz_rule fixed(8 * 3600);
    zdate::civil fixed_fields = zdate::to_civil(timestamp, fixed);
    ASSERT_TEST(fixed_fields.year == 2024);
    ASSERT_TEST(fixed_fields.hour == 20);
    ASSERT_TEST(fixed_fields.minute == 34);
    ASSERT_TEST(zdate::format(timestamp, "%F %T %z", fixed) == "2024-02-29 20:34:56 +0800");
    ASSERT_TEST(zdate::format(timestamp, std::string("%F %T"), fixed) == "2024-02-29 20:34:56");

    char buffer[64] = {0};
    s32 written = zdate::format_to(buffer, sizeof(buffer), timestamp, "%F %T %z", fixed);
    ASSERT_TEST(written == 25);
    ASSERT_TEST(std::string(buffer) == "2024-02-29 20:34:56 +0800");

    s64 parsed = 0;
    ASSERT_TEST(zdate::parse("2024-02-29 20:34:56", "%F %T", fixed, parsed));
    ASSERT_TEST(parsed == timestamp);
    ASSERT_TEST(zdate::parse(std::string("2024-02-29 20:34:56"), std::string("%F %T"), fixed, parsed));
    ASSERT_TEST(parsed == timestamp);
    ASSERT_TEST(zdate::parse("2024-02-29 20:34:56 +0800", "%F %T %z", fixed, parsed));
    ASSERT_TEST(parsed == timestamp);

    ASSERT_TEST(zdate::timestamp_from_civil(2024, 3, 31, 1, 0, 0, 0, g_rule_dst_start));
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 10, 27, 1, 0, 0, 0, g_rule_dst_end));
    zdate::tz_rule dst_rule(&test_dst_offset, nullptr);

    s64 before_dst = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 3, 31, 0, 30, 0, 0, before_dst));
    ASSERT_TEST(zdate::format(before_dst, "%F %T %z", dst_rule) == "2024-03-31 01:30:00 +0100");

    s64 after_dst = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 3, 31, 1, 30, 0, 0, after_dst));
    ASSERT_TEST(zdate::format(after_dst, "%F %T %z", dst_rule) == "2024-03-31 03:30:00 +0200");

    ASSERT_TEST(zdate::parse("2024-03-31 01:30:00", "%F %T", dst_rule, parsed));
    ASSERT_TEST(parsed == before_dst);
    ASSERT_TEST(zdate::parse("2024-03-31 03:30:00", "%F %T", dst_rule, parsed));
    ASSERT_TEST(parsed == after_dst);
    ASSERT_TEST(!zdate::parse("2024-03-31 02:30:00", "%F %T", dst_rule, parsed));
    ASSERT_TEST(!zdate::parse("2024-10-27 02:30:00", "%F %T", dst_rule, parsed));

    s64 after_fallback = 0;
    ASSERT_TEST(zdate::timestamp_from_civil(2024, 10, 27, 3, 30, 0, 0, after_fallback));
    ASSERT_TEST(zdate::parse("2024-10-27 04:30:00", "%F %T", dst_rule, parsed));
    ASSERT_TEST(parsed == after_fallback);
    return 0;
}

s32 test_clock()
{
    s64 now_sec = zdate::now_sec();
    s64 now_ms = zdate::now_ms();
    ASSERT_TEST(now_sec > 0);
    ASSERT_TEST(now_ms / 1000 >= now_sec - 1);
    ASSERT_TEST(now_ms / 1000 <= now_sec + 1);
    s64 first = zdate::steady_ns();
    s64 second = zdate::steady_ns();
    ASSERT_TEST(second >= first);
    ASSERT_TEST(zdate::steady_us() > 0);
    return 0;
}

int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zdate_test begin. ";

    ASSERT_TEST(test_calendar() == 0);
    ASSERT_TEST(test_weekday_and_starts() == 0);
    ASSERT_TEST(test_format_parse() == 0);
    ASSERT_TEST(test_tz_rule() == 0);
    ASSERT_TEST(test_clock() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
