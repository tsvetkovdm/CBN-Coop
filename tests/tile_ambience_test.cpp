#include "catch/catch.hpp"
#include "map/lightmap.h"
#include "tiles/ambience.h"

TEST_CASE("sun_shadow_follows_the_sun", "[tiles][ambience]") {
    SECTION("no shadow at night, at sunrise, at sunset or under heavy clouds") {
        CHECK_FALSE(tile_ambience::sun_shadow_at(0.0f, 1.0f).has_value());
        CHECK_FALSE(tile_ambience::sun_shadow_at(1.0f, 1.0f).has_value());
        CHECK_FALSE(tile_ambience::sun_shadow_at(-0.2f, 1.0f).has_value());
        CHECK_FALSE(tile_ambience::sun_shadow_at(0.5f, 0.2f).has_value());
    }
    SECTION("morning: the shadow goes west") {
        const auto sun = tile_ambience::sun_shadow_at(0.2f, 1.0f);
        REQUIRE(sun.has_value());
        CHECK(sun->x < 0.0f);
        CHECK(sun->y < 0.0f);
    }
    SECTION("noon: the shadow is short and goes north") {
        const auto sun = tile_ambience::sun_shadow_at(0.5f, 1.0f);
        REQUIRE(sun.has_value());
        CHECK(sun->x == Approx(0.0f).margin(0.01f));
        CHECK(sun->y < 0.0f);
        CHECK(sun->y > -1.0f);
        CHECK(sun->opacity == Approx(1.0f));
    }
    SECTION("evening: the shadow goes east") {
        const auto sun = tile_ambience::sun_shadow_at(0.8f, 1.0f);
        REQUIRE(sun.has_value());
        CHECK(sun->x > 0.0f);
    }
    SECTION("low sun: long shadow, but not longer than the limit") {
        const auto low = tile_ambience::sun_shadow_at(0.05f, 1.0f);
        const auto high = tile_ambience::sun_shadow_at(0.4f, 1.0f);
        REQUIRE(low.has_value());
        REQUIRE(high.has_value());
        const auto len = [](const auto& s) { return std::hypot(s.x, s.y); };
        CHECK(len(*low) > len(*high));
        CHECK(len(*low) <= 1.41f);
        CHECK(low->opacity < high->opacity);
    }
}

TEST_CASE("darkness_for_light", "[tiles][ambience]") {
    const auto threshold = LIGHT_AMBIENT_LOW;
    CHECK(tile_ambience::darkness_for_light(LIGHT_AMBIENT_LIT, threshold) == 0.0f);
    CHECK(tile_ambience::darkness_for_light(100.0f, threshold) == 0.0f);
    const auto dim = tile_ambience::darkness_for_light(6.0f, threshold);
    const auto darker = tile_ambience::darkness_for_light(4.0f, threshold);
    const auto edge = tile_ambience::darkness_for_light(threshold, threshold);
    CHECK(dim > 0.0f);
    CHECK(darker > dim);
    CHECK(edge >= darker);
    CHECK(edge < 1.0f);
}
