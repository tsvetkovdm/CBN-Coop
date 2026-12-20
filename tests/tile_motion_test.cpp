#include "catch/catch.hpp"
#include "coordinates.h"
#include "tiles/motion.h"

#include <chrono>

using namespace std::chrono_literals;
using tile_motion::motion_clock;
using tile_motion::tile_offset;

namespace {

/// Start frame @p ms milliseconds after @p t0 and report @p key at @p pos.
auto frame_at(
    tile_motion::motion_tracker& tr, const motion_clock::time_point t0, const int ms,
    const void* key, const tripoint_abs_ms& pos, const bool snap = false) -> tile_offset {
    tile_motion::begin_frame(tr, t0 + std::chrono::milliseconds(ms), 100ms);
    return tile_motion::track(tr, key, pos, snap);
}

} // namespace

TEST_CASE("tile_motion_slide", "[tiles][motion]") {
    auto tr = tile_motion::motion_tracker{};
    const auto t0 = motion_clock::time_point{};
    const auto key = 1;
    const auto a = tripoint_abs_ms(10, 10, 0);
    const auto b = tripoint_abs_ms(11, 10, 0);

    CHECK(frame_at(tr, t0, 0, &key, a) == tile_offset{});
    // a step east: the object is drawn one tile west of its new place, then catches up
    CHECK(frame_at(tr, t0, 10, &key, b) == tile_offset{.x = -1.0f, .y = 0.0f});
    const auto half = frame_at(tr, t0, 60, &key, b);
    CHECK(half.x == Approx(-0.5f));
    CHECK(tile_motion::is_sliding(tr, t0 + 60ms));
    CHECK(frame_at(tr, t0, 110, &key, b) == tile_offset{});
    CHECK_FALSE(tile_motion::is_sliding(tr, t0 + 110ms));
}

TEST_CASE("tile_motion_snaps", "[tiles][motion]") {
    auto tr = tile_motion::motion_tracker{};
    const auto t0 = motion_clock::time_point{};
    const auto key = 1;
    const auto a = tripoint_abs_ms(10, 10, 0);

    frame_at(tr, t0, 0, &key, a);
    SECTION("long jump") {
        CHECK(frame_at(tr, t0, 10, &key, a + tripoint(5, 0, 0)) == tile_offset{});
    }
    SECTION("other z-level") {
        CHECK(frame_at(tr, t0, 10, &key, a + tripoint(1, 0, 1)) == tile_offset{});
    }
    SECTION("vehicle") {
        CHECK(frame_at(tr, t0, 10, &key, a + tripoint(1, 0, 0), true) == tile_offset{});
    }
    SECTION("not seen in the previous frame") {
        tile_motion::begin_frame(tr, t0 + 10ms, 100ms);
        CHECK(frame_at(tr, t0, 20, &key, a + tripoint(1, 0, 0)) == tile_offset{});
    }
}

TEST_CASE("tile_motion_lag_is_limited", "[tiles][motion]") {
    auto tr = tile_motion::motion_tracker{};
    const auto t0 = motion_clock::time_point{};
    const auto key = 1;
    auto pos = tripoint_abs_ms(10, 10, 0);

    frame_at(tr, t0, 0, &key, pos);
    // fast steps east: the lag grows, but stays at most 1.5 tiles
    auto off = tile_offset{};
    for (auto i = 1; i <= 5; ++i) {
        pos += tripoint_east;
        off = frame_at(tr, t0, i, &key, pos);
    }
    CHECK(off.x == Approx(-1.5f).margin(0.05f));
    CHECK(off.y == 0.0f);
}
