/*
* Copyright (C) 2019 YaweiZhang <yawei.zhang@foxmail.com>.
* All rights reserved
* This file is part of the zbase, used MIT License.
*/



#include <limits>
#include <unordered_map>
#include <unordered_set>
#include "fn_log.h"
#include "zprof.h"
#include "zforeach.h"
#include "zlist.h"
#include "zarray.h"
#include "test_common.h"
#include "zpoint.h"


static bool near_value(float lhs, float rhs, float eps = 0.0001f)
{
    return fabsf(lhs - rhs) <= eps;
}

s32 zpoint_test()
{
    zpoint pos;
    ASSERT_TEST(pos.is_zero());
    ASSERT_TEST(pos.x == 0.0f && pos.y == 0.0f && pos.z == 0.0f);
    ASSERT_TEST(pos.is_valid());
    ASSERT_TEST(pos.is_equal(zpoint(0.0f, 0.0f, 0.0f)));

    pos.set(1.0f, 2.0f, 3.0f);
    ASSERT_TEST(!pos.is_zero());
    ASSERT_TEST(pos.is_valid());
    ASSERT_TEST(pos.is_equal(zpoint(1.00001f, 2.0f, 3.0f), 0.001f));
    ASSERT_TEST(!pos.is_equal(zpoint(1.0f, 2.0f, 3.1f)));
    ASSERT_TEST(pos.is_equal_2d(zpoint(1.0f, 2.0f, -5.0f)));
    ASSERT_TEST(!pos.is_equal_2d(zpoint(1.0f, 2.1f, 3.0f)));

    zpoint copy(pos);
    ASSERT_TEST(copy.is_equal(pos));
    zpoint assigned;
    assigned = pos;
    ASSERT_TEST(assigned.is_equal(pos));
    assigned.reset();
    ASSERT_TEST(assigned.is_zero());
    ASSERT_TEST(!pos.is_zero());

    zpoint invalid;
    invalid.x = std::numeric_limits<float>::quiet_NaN();
    ASSERT_TEST(!invalid.is_valid());
    invalid.set(0.0f, std::numeric_limits<float>::infinity(), 0.0f);
    ASSERT_TEST(!invalid.is_valid());

    zpoint a(1.0f, 2.0f, 3.0f);
    zpoint b(4.0f, 6.0f, 3.0f);
    ASSERT_TEST(near_value(a.dot(b), 4.0f + 12.0f + 9.0f));
    ASSERT_TEST(near_value(a.dot_2d(b), 4.0f + 12.0f));
    ASSERT_TEST(near_value(a.square_length(), 14.0f));
    ASSERT_TEST(near_value(a.length(), sqrtf(14.0f)));
    ASSERT_TEST(near_value(a.square_length_2d(), 5.0f));
    ASSERT_TEST(near_value(a.length_2d(), sqrtf(5.0f)));
    ASSERT_TEST(near_value(a.square_distance(), 14.0f));
    ASSERT_TEST(near_value(a.distance(), sqrtf(14.0f)));
    ASSERT_TEST(near_value(a.square_distance_2d(), 5.0f));
    ASSERT_TEST(near_value(a.distance_2d(), sqrtf(5.0f)));

    ASSERT_TEST(near_value(a.square_distance_to(b), 25.0f));
    ASSERT_TEST(near_value(a.distance_to(b), 5.0f));
    ASSERT_TEST(near_value(a.square_distance_to_2d(b), 25.0f));
    ASSERT_TEST(near_value(a.distance_to_2d(b), 5.0f));
    ASSERT_TEST(near_value(a.square_distance_to(a), 0.0f));
    ASSERT_TEST(near_value(a.distance_to(a), 0.0f));

    zpoint unit_x(1.0f, 0.0f, 0.0f);
    zpoint unit_y(0.0f, 1.0f, 0.0f);
    zpoint cross_xy = unit_x.det(unit_y);
    ASSERT_TEST(near_value(cross_xy.z, 1.0f));
    ASSERT_TEST(cross_xy.is_equal(unit_x.cross(unit_y)));
    ASSERT_TEST(near_value(unit_x.det_2d(unit_y).z, 1.0f));
    ASSERT_TEST(unit_x.det_2d(unit_y).is_equal(unit_x.cross_2d(unit_y)));

    zpoint negated = -a;
    ASSERT_TEST(negated.is_equal(zpoint(-1.0f, -2.0f, -3.0f)));
    ASSERT_TEST((a + b).is_equal(zpoint(5.0f, 8.0f, 6.0f)));
    ASSERT_TEST((b - a).is_equal(zpoint(3.0f, 4.0f, 0.0f)));
    ASSERT_TEST((a * 2.0f).is_equal(zpoint(2.0f, 4.0f, 6.0f)));
    ASSERT_TEST((a / 2.0f).is_equal(zpoint(0.5f, 1.0f, 1.5f)));
    ASSERT_TEST((a * b).is_equal(zpoint(4.0f, 12.0f, 9.0f)));
    ASSERT_TEST((b / a).is_equal(zpoint(4.0f, 3.0f, 1.0f)));
    zpoint accumulated = a;
    accumulated += b;
    ASSERT_TEST(accumulated.is_equal(zpoint(5.0f, 8.0f, 6.0f)));
    accumulated -= b;
    ASSERT_TEST(accumulated.is_equal(a));
    accumulated *= 2.0f;
    ASSERT_TEST(accumulated.is_equal(zpoint(2.0f, 4.0f, 6.0f)));
    accumulated /= 2.0f;
    ASSERT_TEST(accumulated.is_equal(a));
    accumulated *= b;
    ASSERT_TEST(accumulated.is_equal(zpoint(4.0f, 12.0f, 9.0f)));
    accumulated /= b;
    ASSERT_TEST(accumulated.is_equal(a));
    return 0;
}

s32 zpoint_normalize_test()
{
    zpoint zero;
    ASSERT_TEST(!zero.normalize());
    ASSERT_TEST(zero.is_zero());

    zpoint direction(3.0f, 4.0f, 0.0f);
    ASSERT_TEST(direction.normalize());
    ASSERT_TEST(direction.is_normalized());
    ASSERT_TEST(near_value(direction.x, 0.6f));
    ASSERT_TEST(near_value(direction.y, 0.8f));
    ASSERT_TEST(near_value(direction.length(), 1.0f));

    zpoint normalized = zpoint(0.0f, 2.0f, 0.0f).const_normalize();
    ASSERT_TEST(normalized.is_equal(zpoint(0.0f, 1.0f, 0.0f)));
    ASSERT_TEST(zpoint().safe_normalize().is_zero());
    ASSERT_TEST(zpoint(0.0f, 2.0f, 0.0f).safe_normalize().is_equal(zpoint(0.0f, 1.0f, 0.0f)));

    zpoint plane(1.0f, 1.0f, 5.0f);
    ASSERT_TEST(plane.normalize_2d());
    ASSERT_TEST(plane.z == 0.0f);
    ASSERT_TEST(plane.is_normalized());
    ASSERT_TEST(near_value(plane.x, sqrtf(0.5f)));
    ASSERT_TEST(near_value(plane.y, sqrtf(0.5f)));
    ASSERT_TEST(near_value(plane.length_2d(), 1.0f));
    ASSERT_TEST(zpoint(0.0f, 0.0f, 5.0f).const_normalize_2d().is_zero());
    ASSERT_TEST(zpoint(0.0f, 0.0f, 5.0f).safe_normalize_2d().is_zero());
    ASSERT_TEST(zpoint(0.0f, 2.0f, 5.0f).safe_normalize_2d().is_equal(zpoint(0.0f, 1.0f, 0.0f)));
    return 0;
}

s32 zpoint_angle_test()
{
    zpoint pos;
    ASSERT_TEST(pos.from_angle(0.0f));
    ASSERT_TEST(pos.is_equal(zpoint(1.0f, 0.0f, 0.0f)));
    ASSERT_TEST(near_value(pos.to_angle(), 0.0f));
    ASSERT_TEST(pos.from_angle(90.0f));
    ASSERT_TEST(near_value(pos.x, 0.0f));
    ASSERT_TEST(near_value(pos.y, 1.0f));
    ASSERT_TEST(near_value(pos.to_angle(), 90.0f));
    ASSERT_TEST(near_value(pos.to_agnle(), 90.0f));
    ASSERT_TEST(pos.from_angle(180.0f));
    ASSERT_TEST(near_value(pos.x, -1.0f));
    ASSERT_TEST(near_value(pos.y, 0.0f));
    ASSERT_TEST(near_value(pos.to_angle(), 180.0f));
    ASSERT_TEST(pos.from_angle(270.0f));
    ASSERT_TEST(near_value(pos.x, 0.0f));
    ASSERT_TEST(near_value(pos.y, -1.0f));
    ASSERT_TEST(near_value(pos.to_angle(), 270.0f));
    ASSERT_TEST(near_value(pos.to_agnle(), 270.0f));
    ASSERT_TEST(pos.from_angle(45.0f));
    ASSERT_TEST(near_value(pos.to_angle(), 45.0f));
    ASSERT_TEST(zpoint().to_angle() == 0.0f);
    ASSERT_TEST(near_value(zpoint(1.0f, 1.0f, 0.0f).to_angle(), 45.0f));
    ASSERT_TEST(near_value(zpoint(-1.0f, 1.0f, 0.0f).to_angle(), 135.0f));
    ASSERT_TEST(near_value(zpoint(-1.0f, -1.0f, 0.0f).to_angle(), 225.0f));
    ASSERT_TEST(near_value(zpoint(1.0f, -1.0f, 0.0f).to_angle(), 315.0f));

    zpoint sphere;
    ASSERT_TEST(sphere.from_uv(0.0f, 0.0f));
    ASSERT_TEST(sphere.is_equal(zpoint(0.0f, 0.0f, 1.0f)));
    ASSERT_TEST(sphere.from_uv(0.0f, 0.5f));
    ASSERT_TEST(sphere.is_equal(zpoint(1.0f, 0.0f, 0.0f)));
    ASSERT_TEST(sphere.is_normalized());
    zpoint uv = zpoint::new_from_uv(0.25f, 0.5f);
    ASSERT_TEST(uv.is_equal(zpoint(0.0f, 1.0f, 0.0f)));
    ASSERT_TEST(uv.is_normalized());
    zpoint uv2 = zpoint::new_from_uv2(0.0f, 0.0f);
    ASSERT_TEST(uv2.is_equal(zpoint(1.0f, 0.0f, 0.0f)));
    uv2 = zpoint::new_from_uv2(0.0f, 0.5f);
    ASSERT_TEST(uv2.is_equal(zpoint(0.0f, 1.0f, 1.0f)));
    return 0;
}

s32 zpoint_bench_test()
{
    zpoint pos;
    ASSERT_TEST(pos.is_zero());
    ASSERT_TEST(!pos.normalize());
    pos = { 1, 1, 1 };
    ASSERT_TEST(pos.normalize());
    ASSERT_TEST(abs(pos.length() - 1.0) < zpoint::kFloatPrecision);
    ASSERT_TEST(near_value(zpoint::INVERSE_SQRT(4.0f), 0.5f, 0.01f));
    ASSERT_TEST(near_value(zpoint::INVERSE_SQRT(2.0f), 0.70710678f, 0.01f));
    return 0;
}

int main(int argc, char *argv[])
{
    ztest_init();
    PROF_DEFINE_AUTO_ANON_RECORD(delta, "self use mem in main func begin and exit");
    PROF_OUTPUT_SELF_MEM("self use mem in main func begin and exit");

    LogDebug() << " main begin test. ";

    ASSERT_TEST(zpoint_test() == 0);
    ASSERT_TEST(zpoint_normalize_test() == 0);
    ASSERT_TEST(zpoint_angle_test() == 0);
    ASSERT_TEST(zpoint_bench_test() == 0);

    LogInfo() << "all test finish .";
    return 0;
}
