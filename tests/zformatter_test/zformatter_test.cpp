/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/


#include <limits>
#include <cmath>
#include <new>
#include <cstdlib>
#include <stdlib.h>
#include <time.h>
#include <thread>
#include "test_common.h"
#include "zformatter.h"

static bool g_track_alloc = false;
static size_t g_alloc_count = 0;

void* operator new(size_t size)
{
    if (g_track_alloc)
    {
        g_alloc_count++;
    }
    void* ptr = malloc(size == 0 ? 1 : size);
    if (ptr == nullptr)
    {
        throw std::bad_alloc();
    }
    return ptr;
}

void* operator new[](size_t size)
{
    if (g_track_alloc)
    {
        g_alloc_count++;
    }
    void* ptr = malloc(size == 0 ? 1 : size);
    if (ptr == nullptr)
    {
        throw std::bad_alloc();
    }
    return ptr;
}

void operator delete(void* ptr) noexcept
{
    free(ptr);
}

void operator delete[](void* ptr) noexcept
{
    free(ptr);
}

void operator delete(void* ptr, size_t) noexcept
{
    free(ptr);
}

void operator delete[](void* ptr, size_t) noexcept
{
    free(ptr);
}

static std::string ptr_hex(const void* ptr)
{
    char buf[32];
    snprintf(buf, sizeof(buf), "0x%llX", (unsigned long long)(uintptr_t)ptr);
    return std::string(buf);
}

static s32 test_construct_and_fmt()
{
    zformatter invalid;
    ASSERT_TEST(invalid.data() == nullptr);
    ASSERT_TEST(invalid.size() == 0);
    ASSERT_TEST(invalid.capacity() == 0);
    ASSERT_TEST(invalid.empty());
    ASSERT_TEST(invalid.full());
    ASSERT_TEST(!invalid.truncated());
    ASSERT_TEST(std::string(invalid.c_str()) == "");
    ASSERT_TEST(invalid.str() == "");
    ASSERT_TEST(!invalid.write_str("x"));
    ASSERT_TEST(!invalid.write_block("x", 1));
    ASSERT_TEST(!invalid.write_block(nullptr, 0));
    ASSERT_TEST(!invalid.write_char('x'));
    ASSERT_TEST(!invalid.write_indent(1));
    ASSERT_TEST(!invalid.write_hyphen(1));
    ASSERT_TEST(!invalid.write_number((unsigned long long)1));
    ASSERT_TEST(!invalid.write_human_count(1));
    ASSERT_TEST(!invalid.write_human_time(1));
    ASSERT_TEST(!invalid.write_human_mem(1));
    ASSERT_TEST(!invalid.write_percent(0.5));
    ASSERT_TEST(!invalid.write_date(0));
    ASSERT_TEST(!invalid.write_hex_text("x", 1));
    ASSERT_TEST(!invalid.write_bin_text("x", 1));
    invalid.clear();
    ASSERT_TEST(invalid.size() == 0);

    char buffer[64];
    zformatter view(buffer, sizeof(buffer));
    ASSERT_TEST(view.data() == buffer);
    ASSERT_TEST(view.capacity() == 64);
    ASSERT_TEST(view.size() == 0);
    ASSERT_TEST(view.empty());
    ASSERT_TEST(!view.full());
    ASSERT_TEST(!view.truncated());
    ASSERT_TEST(std::string(view.c_str()) == "");
    ASSERT_TEST(view.write_str("abc"));
    ASSERT_TEST(view.size() == 3);
    ASSERT_TEST(view.str() == "abc");
    ASSERT_TEST(view.end() - view.begin() == 3);
    ASSERT_TEST(buffer[3] == '\0');
    ASSERT_TEST(view.write_str("def"));
    ASSERT_TEST(view.str() == "abcdef");
    view.clear();
    ASSERT_TEST(view.empty());
    ASSERT_TEST(!view.truncated());
    ASSERT_TEST(buffer[0] == '\0');
    ASSERT_TEST(view.write_str("xy"));
    ASSERT_TEST(view.str() == "xy");
    ASSERT_TEST(view.attach(buffer, sizeof(buffer)));
    ASSERT_TEST(view.empty());
    ASSERT_TEST(!view.attach(nullptr, 10));
    ASSERT_TEST(view.data() == nullptr);
    ASSERT_TEST(view.capacity() == 0);
    ASSERT_TEST(std::string(view.c_str()) == "");
    ASSERT_TEST(view.write_str("z") == false);

    zformatter default_static;
    ASSERT_TEST(default_static.data() == nullptr);

    zformatter_static<128> a;
    ASSERT_TEST(a.capacity() == 128);
    ASSERT_TEST(a.empty());
    ASSERT_TEST(!a.full());
    ASSERT_TEST(a.write_str("hello"));
    ASSERT_TEST(a.str() == "hello");

    zformatter_static<128> b("hello %d %s", 42, "world");
    ASSERT_TEST(b.str() == "hello 42 world");

    zformatter_static<64> c{"only"};
    ASSERT_TEST(c.str() == "only");

    const char* runtime_text = "runtime";
    zformatter_static<64> d(runtime_text);
    ASSERT_TEST(d.str() == "runtime");

    zformatter_static<64> e("no extra args");
    ASSERT_TEST(e.str() == "no extra args");

    zformatter_static<128> multi("%d %u %lld %llu %.2f %x %X %% %zu", -7, 7U,
        std::numeric_limits<long long>::min(), std::numeric_limits<unsigned long long>::max(),
        1.25, 254, 254, (size_t)12);
    ASSERT_TEST(multi.str() == "-7 7 -9223372036854775808 18446744073709551615 1.25 fe FE % 12");

    zformatter_static<128> appended("prefix:");
    ASSERT_TEST(appended.fmt("%s=%d", "value", 9));
    ASSERT_TEST(appended.str() == "prefix:value=9");

    zformatter_static<128> long_value("%ld", (long)123);
    ASSERT_TEST(long_value.str() == "123");

    zformatter_static<8> exact("1234567");
    ASSERT_TEST(exact.str() == "1234567");
    ASSERT_TEST(!exact.truncated());
    ASSERT_TEST(exact.full());

    zformatter_static<8> over("12345678");
    ASSERT_TEST(over.str() == "1234567");
    ASSERT_TEST(over.size() == 7);
    ASSERT_TEST(over.truncated());
    ASSERT_TEST(over.full());

    zformatter_static<1> one;
    ASSERT_TEST(one.empty());
    ASSERT_TEST(one.full());
    ASSERT_TEST(one.size() == 0);
    ASSERT_TEST(std::string(one.c_str()) == "");
    ASSERT_TEST(!one.fmt("%d", 1));
    ASSERT_TEST(one.truncated());
    ASSERT_TEST(one.size() == 0);
    ASSERT_TEST(one.c_str()[0] == '\0');

    zformatter_static<2> two;
    ASSERT_TEST(!two.full());
    ASSERT_TEST(two.write_str("a"));
    ASSERT_TEST(two.full());
    ASSERT_TEST(two.str() == "a");
    ASSERT_TEST(!two.write_str("b"));
    ASSERT_TEST(two.str() == "a");
    ASSERT_TEST(two.truncated());

    zformatter_static<64> keep("keep");
    char bad_format[] = { '%', '\0' };
    ASSERT_TEST(!keep.fmt(bad_format));
    ASSERT_TEST(keep.str() == "keep");
    ASSERT_TEST(keep.size() == 4);
    ASSERT_TEST(!keep.truncated());
    ASSERT_TEST(keep.c_str()[4] == '\0');

    zformatter_static<64> empty_fmt;
    char empty_format[] = "";
    ASSERT_TEST(empty_fmt.fmt(empty_format));
    ASSERT_TEST(empty_fmt.empty());
    ASSERT_TEST(!empty_fmt.truncated());

    return 0;
}

static s32 test_truncation_and_raw()
{
    char raw[4];
    zformatter view(raw, sizeof(raw));
    ASSERT_TEST(!view.fmt("%d", 1234));
    ASSERT_TEST(view.str() == "123");
    ASSERT_TEST(view.size() == 3);
    ASSERT_TEST(view.truncated());
    ASSERT_TEST(raw[3] == '\0');
    ASSERT_TEST(view.full());
    ASSERT_TEST(!view.write_str("x"));
    ASSERT_TEST(view.str() == "123");
    view.clear();
    ASSERT_TEST(view.empty());
    ASSERT_TEST(!view.truncated());
    ASSERT_TEST(view.fmt("ab"));
    ASSERT_TEST(view.str() == "ab");
    ASSERT_TEST(!view.write_str("cd"));
    ASSERT_TEST(view.str() == "abc");
    ASSERT_TEST(view.truncated());
    ASSERT_TEST(raw[3] == '\0');

    char bytes_with_nul[3] = { 'a', '\0', 'b' };
    zformatter_static<64> raw_formatter;
    ASSERT_TEST(raw_formatter.write_block(bytes_with_nul, 3));
    ASSERT_TEST(raw_formatter.size() == 3);
    ASSERT_TEST(raw_formatter.str().size() == 3);
    ASSERT_TEST(raw_formatter.str()[1] == '\0');
    ASSERT_TEST(raw_formatter.c_str()[3] == '\0');
    raw_formatter.clear();
    ASSERT_TEST(raw_formatter.write_str("x\0y"));
    ASSERT_TEST(raw_formatter.size() == 1);
    ASSERT_TEST(raw_formatter.str() == "x");
    raw_formatter.clear();
    ASSERT_TEST(raw_formatter.write_str("%d %s %n %"));
    ASSERT_TEST(raw_formatter.str() == "%d %s %n %");
    ASSERT_TEST(raw_formatter.size() == 10);
    raw_formatter.clear();
    ASSERT_TEST(raw_formatter.write_block("abc", 3));
    ASSERT_TEST(raw_formatter.write_block(nullptr, 0));
    ASSERT_TEST(raw_formatter.str() == "abc");
    ASSERT_TEST(raw_formatter.size() == 3);
    ASSERT_TEST(!raw_formatter.write_block(nullptr, 3));
    ASSERT_TEST(raw_formatter.str() == "abc");
    ASSERT_TEST(raw_formatter.size() == 3);

    raw_formatter.clear();
    ASSERT_TEST(raw_formatter.write_char('\0', 2));
    ASSERT_TEST(raw_formatter.size() == 2);
    ASSERT_TEST(raw_formatter.str().size() == 2);
    ASSERT_TEST(raw_formatter.str()[0] == '\0');
    ASSERT_TEST(raw_formatter.str()[1] == '\0');
    ASSERT_TEST(raw_formatter.c_str()[2] == '\0');
    ASSERT_TEST(raw_formatter.write_char('q'));
    ASSERT_TEST(raw_formatter.size() == 3);
    ASSERT_TEST(raw_formatter.str()[2] == 'q');

    zformatter_static<128> exact_128;
    std::string s127(127, 'a');
    ASSERT_TEST(exact_128.fmt("%s", s127.c_str()));
    ASSERT_TEST(exact_128.size() == 127);
    ASSERT_TEST(!exact_128.truncated());
    ASSERT_TEST(exact_128.full());
    ASSERT_TEST(exact_128.c_str()[127] == '\0');
    ASSERT_TEST(!exact_128.write_str("b"));
    ASSERT_TEST(exact_128.size() == 127);
    ASSERT_TEST(exact_128.truncated());

    char* large_buffer = new char[131072];
    zformatter large_view(large_buffer, 131072);
    ASSERT_TEST(large_view.write_char('a', 131071));
    ASSERT_TEST(large_view.size() == 131071);
    ASSERT_TEST(large_view.full());
    ASSERT_TEST(!large_view.truncated());
    ASSERT_TEST(large_view.c_str()[131071] == '\0');
    ASSERT_TEST(!large_view.write_char('b'));
    ASSERT_TEST(large_view.size() == 131071);
    ASSERT_TEST(large_view.truncated());
    ASSERT_TEST(large_view.c_str()[131071] == '\0');
    ASSERT_TEST(large_view.c_str()[0] == 'a');
    ASSERT_TEST(large_view.c_str()[131070] == 'a');
    delete[] large_buffer;

    static zformatter_static<131072> large_static;
    ASSERT_TEST(large_static.capacity() == 131072);
    ASSERT_TEST(large_static.empty());
    ASSERT_TEST(large_static.write_char('z', 131071));
    ASSERT_TEST(large_static.size() == 131071);
    ASSERT_TEST(large_static.full());
    ASSERT_TEST(!large_static.write_char('y'));
    ASSERT_TEST(large_static.truncated());

    char guarded[24];
    memset(guarded, '#', sizeof(guarded));
    char* inner = guarded + 8;
    zformatter guarded_view(inner, 8);
    ASSERT_TEST(!guarded_view.fmt("%s", "1234567890"));
    ASSERT_TEST(guarded_view.truncated());
    guarded_view.clear();
    ASSERT_TEST(!guarded_view.write_number((unsigned long long)7, 100));
    ASSERT_TEST(guarded_view.size() == 7);
    ASSERT_TEST(guarded_view.str() == "0000000");
    guarded_view.clear();
    ASSERT_TEST(!guarded_view.write_char('A', 20));
    ASSERT_TEST(guarded_view.size() == 7);
    guarded_view.clear();
    ASSERT_TEST(!guarded_view.write_hex_text("abcdefghijk", 11));
    ASSERT_TEST(guarded_view.size() == 7);
    guarded_view.clear();
    ASSERT_TEST(!guarded_view.write_bin_text("abcdefghijk", 11));
    ASSERT_TEST(guarded_view.size() == 7);
    for (size_t i = 0; i < 8; i++)
    {
        ASSERT_TEST(guarded[i] == '#');
        ASSERT_TEST(guarded[16 + i] == '#');
    }
    ASSERT_TEST(inner[7] == '\0');

    return 0;
}

static zformatter_static<64> make_value()
{
    zformatter_static<64> value("returned");
    return value;
}

static s32 test_copy_move_lifetime()
{
    zformatter_static<64> returned = make_value();
    ASSERT_TEST(returned.str() == "returned");

    zformatter_static<64> src("abc");
    zformatter_static<64> copied(src);
    ASSERT_TEST(copied.str() == "abc");
    ASSERT_TEST(copied.data() != src.data());
    ASSERT_TEST(copied.write_str("d"));
    ASSERT_TEST(copied.str() == "abcd");
    ASSERT_TEST(src.str() == "abc");

    zformatter_static<64> assigned;
    assigned = src;
    ASSERT_TEST(assigned.str() == "abc");
    ASSERT_TEST(assigned.data() != src.data());
    zformatter_static<64>& assigned_self = assigned;
    assigned = assigned_self;
    ASSERT_TEST(assigned.str() == "abc");
    assigned.write_str("!");
    ASSERT_TEST(assigned.str() == "abc!");
    ASSERT_TEST(src.str() == "abc");

    zformatter_static<8> truncated_source("123456789");
    ASSERT_TEST(truncated_source.truncated());
    zformatter_static<8> truncated_copy(truncated_source);
    ASSERT_TEST(truncated_copy.truncated());
    ASSERT_TEST(truncated_copy.str() == "1234567");

    zformatter_static<64> moved(std::move(src));
    ASSERT_TEST(moved.str() == "abc");
    ASSERT_TEST(src.empty());
    ASSERT_TEST(src.size() == 0);
    ASSERT_TEST(std::string(src.c_str()) == "");
    ASSERT_TEST(src.write_str("again"));
    ASSERT_TEST(src.str() == "again");

    zformatter_static<64> move_target("old");
    move_target = std::move(moved);
    ASSERT_TEST(move_target.str() == "abc");
    ASSERT_TEST(moved.empty());
    ASSERT_TEST(std::string(moved.c_str()) == "");
    zformatter_static<64>& move_target_self = move_target;
    move_target = std::move(move_target_self);
    ASSERT_TEST(move_target.str() == "abc");

    char shared[32];
    zformatter view1(shared, sizeof(shared));
    ASSERT_TEST(view1.write_str("abc"));
    zformatter view2(view1);
    ASSERT_TEST(view2.data() == view1.data());
    ASSERT_TEST(view2.write_str("d"));
    ASSERT_TEST(view2.str() == "abcd");
    ASSERT_TEST(view1.data() == view2.data());
    ASSERT_TEST(view1.size() == 3);
    ASSERT_TEST(shared[4] == '\0');
    zformatter view3(std::move(view1));
    ASSERT_TEST(view3.data() == shared);
    ASSERT_TEST(view3.str() == "abc");
    ASSERT_TEST(view1.data() == nullptr);
    ASSERT_TEST(view1.capacity() == 0);
    ASSERT_TEST(view1.empty());
    ASSERT_TEST(std::string(view1.c_str()) == "");

    zformatter_static<32> inline_object("hi");
    zformatter sliced_view = inline_object;
    ASSERT_TEST(sliced_view.data() == inline_object.data());
    ASSERT_TEST(sliced_view.str() == "hi");
    ASSERT_TEST(sliced_view.write_str("!"));
    ASSERT_TEST(sliced_view.str() == "hi!");
    ASSERT_TEST(sliced_view.data() == inline_object.data());
    ASSERT_TEST(std::string(inline_object.c_str()) == "hi!");
    ASSERT_TEST(inline_object.size() == 2);

    ASSERT_TEST(sizeof(zformatter_static<128>) == sizeof(zformatter) + 128);

    return 0;
}

static s32 test_stream()
{
    zformatter_static<512> f;
    f << true << " " << false << " " << 'A' << " " << (signed char)-5 << " " << (u8)200;
    ASSERT_TEST(f.str() == "true false A -5 200");

    f.clear();
    f << (s16)-12 << " " << (u16)12 << " " << (s32)-34 << " " << (u32)34 << " "
      << (s64)-56 << " " << (u64)56 << " " << std::numeric_limits<s64>::min() << " "
      << std::numeric_limits<u64>::max();
    ASSERT_TEST(f.str() == "-12 12 -34 34 -56 56 -9223372036854775808 18446744073709551615");

    const char* null_text = nullptr;
    std::string embedded("a\0b", 3);
    f.clear();
    f << null_text << "|" << std::string("hello") << "|" << embedded;
    ASSERT_TEST(f.str() == std::string("null|hello|a\0b", 14));

    f.clear();
    f << "%s %d %n %";
    ASSERT_TEST(f.str() == "%s %d %n %");
    ASSERT_TEST(f.size() == 10);

    f.clear();
    f << (const void*)nullptr << "|" << nullptr << "|"
      << reinterpret_cast<const void*>((uintptr_t)0x1234) << "|" << (int*)nullptr;
    ASSERT_TEST(f.str() == "null|null|0x1234|null");

    int object = 0;
    f.clear();
    f << (void*)&object;
    ASSERT_TEST(f.str() == ptr_hex(&object));

    f.clear();
    f << 0.0 << " " << -0.0 << " " << 1.5 << " " << -1.25 << " " << 1.23456 << " "
      << 1.0 << " " << 0.0001 << " " << 0.00001 << " " << 1e20 << " " << -2.5;
    ASSERT_TEST(f.str() == "0 0 1.5 -1.25 1.2346 1 0.0001 1.0000e-05 1.0000e+20 -2.5");

    f.clear();
    f << std::numeric_limits<double>::quiet_NaN() << " "
      << std::numeric_limits<double>::infinity() << " "
      << -std::numeric_limits<double>::infinity() << " " << 1.5f;
    ASSERT_TEST(f.str() == "nan inf -inf 1.5");

    std::pair<int, std::string> pair_value(7, "x");
    f.clear();
    f << pair_value;
    ASSERT_TEST(f.str() == "<7:x>");

    std::vector<int> vector_value;
    f.clear();
    f << vector_value;
    ASSERT_TEST(f.str() == "vector:(0)[]");
    vector_value.push_back(1);
    vector_value.push_back(2);
    vector_value.push_back(3);
    f.clear();
    f << vector_value;
    ASSERT_TEST(f.str() == "vector:(3)[1, 2, 3]");
    vector_value.push_back(4);
    vector_value.push_back(5);
    vector_value.push_back(6);
    f.clear();
    f << vector_value;
    ASSERT_TEST(f.str() == "vector:(6)[1, 2, 3, 4, 5, ...]");

    std::list<int> list_value;
    list_value.push_back(8);
    list_value.push_back(9);
    f.clear();
    f << list_value;
    ASSERT_TEST(f.str() == "list:(2)[8, 9]");

    std::deque<int> deque_value;
    deque_value.push_back(3);
    deque_value.push_back(4);
    f.clear();
    f << deque_value;
    ASSERT_TEST(f.str() == "deque:(2)[3, 4]");

    std::set<int> set_value;
    set_value.insert(2);
    set_value.insert(1);
    f.clear();
    f << set_value;
    ASSERT_TEST(f.str() == "set:(2)[1, 2]");

    std::map<int, std::string> map_value;
    map_value[2] = "b";
    map_value[1] = "a";
    f.clear();
    f << map_value;
    ASSERT_TEST(f.str() == "map:(2)[<1:a>, <2:b>]");

    std::unordered_map<int, int> unordered_map_value;
    unordered_map_value[5] = 6;
    f.clear();
    f << unordered_map_value;
    ASSERT_TEST(f.str() == "unordered_map:(1)[<5:6>]");

    std::unordered_set<int> unordered_set_value;
    unordered_set_value.insert(9);
    f.clear();
    f << unordered_set_value;
    ASSERT_TEST(f.str() == "unordered_set:(1)[9]");

    std::array<int, 3> array_value = { { 7, 8, 9 } };
    f.clear();
    f << array_value;
    ASSERT_TEST(f.str() == "array:(3)[7, 8, 9]");

    std::pair<int, std::pair<int, std::pair<int, std::pair<int, int>>>> pair_depth(
        1, std::make_pair(2, std::make_pair(3, std::make_pair(4, 5))));
    f.clear();
    f << pair_depth;
    ASSERT_TEST(f.str() == "<1:<2:<3:<4:5>>>>");

    std::pair<int, std::pair<int, std::pair<int, std::pair<int, std::pair<int, std::pair<int, int>>>>>> pair_over(
        1, std::make_pair(2, std::make_pair(3, std::make_pair(4, std::make_pair(5, std::make_pair(6, 7))))));
    f.clear();
    f << pair_over;
    ASSERT_TEST(f.str() == "<1:<2:<3:<4:<5:...>>>>>");

    zformatter_static<8> small_stream;
    small_stream << 123456789;
    ASSERT_TEST(small_stream.str() == "1234567");
    ASSERT_TEST(small_stream.truncated());
    ASSERT_TEST(small_stream.full());
    small_stream << "x";
    ASSERT_TEST(small_stream.str() == "1234567");

    zformatter_static<8> small_word;
    small_word << "abcdefgh";
    ASSERT_TEST(small_word.str() == "abcdefg");
    ASSERT_TEST(small_word.truncated());

    f.clear();
    f << 'x' << '\0' << 'y';
    ASSERT_TEST(f.size() == 3);
    ASSERT_TEST(f.str().size() == 3);
    ASSERT_TEST(f.str()[1] == '\0');

    return 0;
}

static s32 test_helpers()
{
    zformatter_static<128> f;
    ASSERT_TEST(f.write_number((unsigned long long)0));
    ASSERT_TEST(f.str() == "0");
    f.clear();
    ASSERT_TEST(f.write_number(123ULL, 5));
    ASSERT_TEST(f.str() == "00123");
    f.clear();
    ASSERT_TEST(f.write_number(123ULL, 2));
    ASSERT_TEST(f.str() == "123");
    f.clear();
    ASSERT_TEST(f.write_number((long long)-5));
    ASSERT_TEST(f.str() == "-5");
    f.clear();
    ASSERT_TEST(f.write_number((long long)-5, 3));
    ASSERT_TEST(f.str() == "-05");
    f.clear();
    ASSERT_TEST(f.write_number((long long)-12, 5));
    ASSERT_TEST(f.str() == "-0012");
    f.clear();
    ASSERT_TEST(f.write_number((long long)-12, 2));
    ASSERT_TEST(f.str() == "-12");
    f.clear();
    ASSERT_TEST(f.write_number(std::numeric_limits<long long>::min()));
    ASSERT_TEST(f.str() == "-9223372036854775808");
    f.clear();
    ASSERT_TEST(f.write_number(std::numeric_limits<long long>::min(), 22));
    ASSERT_TEST(f.str() == "-009223372036854775808");
    f.clear();
    ASSERT_TEST(f.write_number(std::numeric_limits<unsigned long long>::max()));
    ASSERT_TEST(f.str() == "18446744073709551615");
    f.clear();
    ASSERT_TEST(f.write_number(std::numeric_limits<unsigned long long>::max(), 22));
    ASSERT_TEST(f.str() == "0018446744073709551615");

    f.clear();
    ASSERT_TEST(f.write_human_count(0));
    ASSERT_TEST(f.str() == "0");
    f.clear();
    ASSERT_TEST(f.write_human_count(999));
    ASSERT_TEST(f.str() == "999");
    f.clear();
    ASSERT_TEST(f.write_human_count(1000));
    ASSERT_TEST(f.str() == "1,000");
    f.clear();
    ASSERT_TEST(f.write_human_count(1234567));
    ASSERT_TEST(f.str() == "1,234,567");
    f.clear();
    ASSERT_TEST(f.write_human_count(-1234));
    ASSERT_TEST(f.str() == "-1,234");
    f.clear();
    ASSERT_TEST(f.write_human_count(std::numeric_limits<long long>::min()));
    ASSERT_TEST(f.str() == "-9,223,372,036,854,775,808");
    f.clear();
    ASSERT_TEST(f.write_human_count(std::numeric_limits<long long>::max()));
    ASSERT_TEST(f.str() == "9,223,372,036,854,775,807");

    f.clear();
    ASSERT_TEST(f.write_human_time(0));
    ASSERT_TEST(f.str() == "0ns");
    f.clear();
    ASSERT_TEST(f.write_human_time(999));
    ASSERT_TEST(f.str() == "999ns");
    f.clear();
    ASSERT_TEST(f.write_human_time(1000));
    ASSERT_TEST(f.str() == "1.000us");
    f.clear();
    ASSERT_TEST(f.write_human_time(1500));
    ASSERT_TEST(f.str() == "1.500us");
    f.clear();
    ASSERT_TEST(f.write_human_time(999999));
    ASSERT_TEST(f.str() == "999.999us");
    f.clear();
    ASSERT_TEST(f.write_human_time(1000000));
    ASSERT_TEST(f.str() == "1.000ms");
    f.clear();
    ASSERT_TEST(f.write_human_time(1500000));
    ASSERT_TEST(f.str() == "1.500ms");
    f.clear();
    ASSERT_TEST(f.write_human_time(1000000000LL));
    ASSERT_TEST(f.str() == "1.000s");
    f.clear();
    ASSERT_TEST(f.write_human_time(1500000000LL));
    ASSERT_TEST(f.str() == "1.500s");
    f.clear();
    ASSERT_TEST(f.write_human_time(-1));
    ASSERT_TEST(f.str() == "invalid");
    f.clear();
    ASSERT_TEST(f.write_human_time(-999));
    ASSERT_TEST(f.str() == "invalid");

    f.clear();
    ASSERT_TEST(f.write_human_mem(0));
    ASSERT_TEST(f.str() == "0B");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1023));
    ASSERT_TEST(f.str() == "1023B");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1024));
    ASSERT_TEST(f.str() == "1.000K");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1536));
    ASSERT_TEST(f.str() == "1.500K");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1024 * 1024));
    ASSERT_TEST(f.str() == "1.000M");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1536 * 1024));
    ASSERT_TEST(f.str() == "1.500M");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1024LL * 1024 * 1024));
    ASSERT_TEST(f.str() == "1.000G");
    f.clear();
    ASSERT_TEST(f.write_human_mem(1536LL * 1024 * 1024));
    ASSERT_TEST(f.str() == "1.500G");
    f.clear();
    ASSERT_TEST(f.write_human_mem(-1));
    ASSERT_TEST(f.str() == "-1B");
    f.clear();
    ASSERT_TEST(f.write_human_mem(-1024));
    ASSERT_TEST(f.str() == "-1.000K");

    f.clear();
    ASSERT_TEST(f.write_char('x', 3));
    ASSERT_TEST(f.str() == "xxx");
    f.clear();
    ASSERT_TEST(f.write_indent(4));
    ASSERT_TEST(f.str() == "    ");
    f.clear();
    ASSERT_TEST(f.write_indent(0));
    ASSERT_TEST(f.empty());
    ASSERT_TEST(f.write_indent(-2));
    ASSERT_TEST(f.empty());
    f.clear();
    ASSERT_TEST(f.write_hyphen(5));
    ASSERT_TEST(f.str() == "-----");
    f.clear();
    ASSERT_TEST(f.write_hyphen(0));
    ASSERT_TEST(f.empty());
    ASSERT_TEST(f.write_hyphen(-2));
    ASSERT_TEST(f.empty());

    f.clear();
    ASSERT_TEST(f.write_percent(0.0));
    ASSERT_TEST(f.str() == "0%");
    f.clear();
    ASSERT_TEST(f.write_percent(0.5));
    ASSERT_TEST(f.str() == "50%");
    f.clear();
    ASSERT_TEST(f.write_percent(0.125));
    ASSERT_TEST(f.str() == "12.5%");
    f.clear();
    ASSERT_TEST(f.write_percent(0.1234));
    ASSERT_TEST(f.str() == "12.34%");
    f.clear();
    ASSERT_TEST(f.write_percent(1.0));
    ASSERT_TEST(f.str() == "100%");
    f.clear();
    ASSERT_TEST(f.write_percent(-0.25));
    ASSERT_TEST(f.str() == "-25%");

    zformatter_static<6> truncated;
    ASSERT_TEST(!truncated.write_number((unsigned long long)123456));
    ASSERT_TEST(truncated.str() == "12345");
    ASSERT_TEST(truncated.truncated());
    truncated.clear();
    ASSERT_TEST(!truncated.write_human_count(1234567));
    ASSERT_TEST(truncated.str() == "1,234");
    ASSERT_TEST(truncated.truncated());
    truncated.clear();
    ASSERT_TEST(!truncated.write_indent(10));
    ASSERT_TEST(truncated.str() == "     ");
    ASSERT_TEST(truncated.truncated());

    return 0;
}

static s32 test_date_and_dump()
{
    zformatter_static<128> f;
    ASSERT_TEST(f.write_date(0));
    ASSERT_TEST(f.str() == "[19700101 00:00:00.000]");
    f.clear();
    ASSERT_TEST(f.write_date(1700000000LL, 123));
    ASSERT_TEST(f.str() == "[20231114 22:13:20.123]");
    f.clear();
    ASSERT_TEST(f.write_date(1700000000LL, 1500));
    ASSERT_TEST(f.str() == "[20231114 22:13:20.999]");
    f.clear();
    ASSERT_TEST(f.write_date(1700000000LL, -5));
    ASSERT_TEST(f.str() == "[20231114 22:13:20.000]");
    f.clear();
    ASSERT_TEST(f.write_date_ms(1700000000123LL));
    ASSERT_TEST(f.str() == "[20231114 22:13:20.123]");
    f.clear();
    ASSERT_TEST(f.write_date_ms(-1));
    ASSERT_TEST(f.str() == "[19691231 23:59:59.999]");
    f.clear();
    ASSERT_TEST(f.write_now_date());
    ASSERT_TEST(f.size() == 23);
    ASSERT_TEST(f.str()[0] == '[');
    ASSERT_TEST(f.str()[22] == ']');
    ASSERT_TEST(f.str()[8] >= '0' && f.str()[8] <= '9');
    ASSERT_TEST(f.str()[9] == ' ');
    ASSERT_TEST(f.str()[12] == ':');
    ASSERT_TEST(f.str()[15] == ':');
    ASSERT_TEST(f.str()[18] == '.');

    zformatter_static<8> truncated_date;
    ASSERT_TEST(!truncated_date.write_date(0));
    ASSERT_TEST(truncated_date.str() == "[197001");
    ASSERT_TEST(truncated_date.truncated());

    unsigned char data[18] = {
        0x41, 0x42, 0x00, 0x0A, 0x20, 0x7E, 0x7F, 0x80,
        0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38,
        0x39, 0x00
    };
    zformatter_static<1024> hex_dump;
    ASSERT_TEST(hex_dump.write_hex_text(data, sizeof(data)));
    std::string expected_hex = ptr_hex(data)
        + ": 41 42 00 0A 20 7E 7F 80 31 32 33 34 35 36 37 38  |AB.. ~..12345678|\n";
    expected_hex += ptr_hex(data + 16) + ": 39 00 ";
    for (size_t i = 2; i < 16; i++)
    {
        expected_hex += "  ";
        if (i < 15)
        {
            expected_hex += " ";
        }
    }
    expected_hex += "  |9.";
    expected_hex += std::string(14, ' ');
    expected_hex += "|\n";
    ASSERT_TEST(hex_dump.str() == expected_hex);

    zformatter_static<256> bin_dump;
    unsigned char bin_data[3] = { 0x41, 0x02, 0xFF };
    ASSERT_TEST(bin_dump.write_bin_text(bin_data, sizeof(bin_data)));
    std::string expected_bin = ptr_hex(bin_data)
        + ": 01000001 00000010 11111111" + std::string(45, ' ') + "\n";
    ASSERT_TEST(bin_dump.str() == expected_bin);

    zformatter_static<64> empty_dump;
    ASSERT_TEST(empty_dump.write_hex_text(nullptr, 0));
    ASSERT_TEST(empty_dump.empty());
    ASSERT_TEST(empty_dump.write_bin_text(nullptr, 0));
    ASSERT_TEST(empty_dump.empty());
    ASSERT_TEST(!empty_dump.write_hex_text(nullptr, 1));
    ASSERT_TEST(empty_dump.empty());
    ASSERT_TEST(!empty_dump.write_bin_text(nullptr, 1));
    ASSERT_TEST(empty_dump.empty());

    zformatter_static<12> tiny_dump;
    ASSERT_TEST(!tiny_dump.write_hex_text(data, sizeof(data)));
    ASSERT_TEST(tiny_dump.truncated());
    ASSERT_TEST(tiny_dump.size() == 11);
    ASSERT_TEST(tiny_dump.str() == ptr_hex(data).substr(0, 11));

    zformatter_static<12> tiny_bin;
    ASSERT_TEST(!tiny_bin.write_bin_text(bin_data, sizeof(bin_data)));
    ASSERT_TEST(tiny_bin.truncated());
    ASSERT_TEST(tiny_bin.size() == 11);
    ASSERT_TEST(tiny_bin.str() == ptr_hex(bin_data).substr(0, 11));

    return 0;
}

static void thread_format_worker(int thread_id, bool* ok)
{
    for (int i = 0; i < 500; i++)
    {
        zformatter_static<64> local("thread:%d", thread_id);
        local << ":" << i;
        if (local.empty())
        {
            *ok = false;
            return;
        }
    }
}

static s32 test_independence_and_allocation()
{
    zformatter_static<64> first("first");
    zformatter_static<64> second("second");
    ASSERT_TEST(first.write_str("-a"));
    ASSERT_TEST(second.write_str("-b"));
    ASSERT_TEST(first.str() == "first-a");
    ASSERT_TEST(second.str() == "second-b");
    ASSERT_TEST(first.write_str("-c"));
    ASSERT_TEST(first.str() == "first-a-c");
    ASSERT_TEST(second.str() == "second-b");

    bool thread_ok = true;
    std::thread worker1(thread_format_worker, 1, &thread_ok);
    std::thread worker2(thread_format_worker, 2, &thread_ok);
    worker1.join();
    worker2.join();
    ASSERT_TEST(thread_ok);

    zformatter_static<128> no_heap;
    g_alloc_count = 0;
    g_track_alloc = true;
    bool format_ok = no_heap.fmt("%s=%d", "k", 42);
    no_heap << ":" << 1.5 << ":" << true << ":" << "x";
    no_heap.write_human_count(12345);
    no_heap.write_human_time(1500);
    no_heap.write_human_mem(1536);
    no_heap.write_number(123ULL, 5);
    no_heap.write_char('!', 2);
    no_heap.write_indent(2);
    no_heap.write_hyphen(2);
    no_heap.write_percent(0.5);
    no_heap.write_date(0);
    no_heap.write_hex_text("ab", 2);
    no_heap.write_bin_text("ab", 2);
    g_track_alloc = false;
    ASSERT_TEST(format_ok);
    ASSERT_TEST(g_alloc_count == 0);

    std::string exported = no_heap.str();
    ASSERT_TEST(exported.size() > 0);

    return 0;
}

int main(int argc, char* argv[])
{
    ztest_init();
    LogDebug() << " zformatter_test begin. ";

#if defined(_WIN32) || defined(WIN32)
    _putenv_s("TZ", "UTC");
    _tzset();
#else
    setenv("TZ", "UTC", 1);
    tzset();
#endif

    ASSERT_TEST(test_construct_and_fmt() == 0);
    ASSERT_TEST(test_truncation_and_raw() == 0);
    ASSERT_TEST(test_copy_move_lifetime() == 0);
    ASSERT_TEST(test_stream() == 0);
    ASSERT_TEST(test_helpers() == 0);
    ASSERT_TEST(test_date_and_dump() == 0);
    ASSERT_TEST(test_independence_and_allocation() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
