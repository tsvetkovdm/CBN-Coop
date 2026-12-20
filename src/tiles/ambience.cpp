#include "tiles/ambience.h"

#include "map/lightmap.h"
#include "options.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace tile_ambience {

namespace {

/// Height of the sun at noon (radians). The game has no latitude; this looks right.
constexpr auto noon_elevation = 60.0f * std::numbers::pi_v<float> / 180.0f;
/// Longest shadow, in tiles per tile of height, so that low sun does not paint the whole screen.
constexpr auto max_shadow_length = 1.4f;
/// Darkness of a dim tile that is almost lit: dim must still look dim.
constexpr auto min_dim_darkness = 0.35f;
/// Darkness of a tile at the limit of the player's vision.
constexpr auto max_darkness = 0.75f;

} // namespace

auto read_settings() -> ambience_settings {
    return {
        .smooth_light = get_option<bool>("SMOOTH_LIGHTING"),
        .ambient_occlusion = get_option<bool>("AMBIENT_OCCLUSION"),
        .sun_shadows = get_option<bool>("SUN_SHADOWS"),
        .strength = static_cast<float>(get_option<int>("SHADOW_STRENGTH")) / 100.0f,
    };
}

auto sun_shadow_at(const float day_fraction, const float daylight) -> std::optional<sun_shadow> {
    if (day_fraction <= 0.0f || day_fraction >= 1.0f || daylight <= 0.25f) { return std::nullopt; }
    const auto angle = std::numbers::pi_v<float> * day_fraction;
    const auto height = std::sin(angle);
    const auto elevation = noon_elevation * height;
    const auto length = std::min(max_shadow_length, 1.0f / std::tan(elevation));
    // weak sun near the horizon and in bad weather
    const auto opacity =
        std::clamp(height / 0.25f, 0.0f, 1.0f) * std::clamp((daylight - 0.25f) / 0.5f, 0.0f, 1.0f);
    if (opacity <= 0.01f) { return std::nullopt; }
    // the sun goes east -> south -> west, so the shadows go west -> north -> east
    return sun_shadow{
        .x = -std::cos(angle) * length,
        .y = -std::sin(angle) * length,
        .opacity = opacity,
    };
}

auto darkness_for_light(const float light, const float vision_threshold) -> float {
    if (light >= LIGHT_AMBIENT_LIT) { return 0.0f; }
    const auto low = std::max(vision_threshold, 0.1f);
    if (light <= low || low >= LIGHT_AMBIENT_LIT) { return max_darkness; }
    const auto t = std::log(light / low) / std::log(LIGHT_AMBIENT_LIT / low);
    return min_dim_darkness
         + (max_darkness - min_dim_darkness) * (1.0f - std::clamp(t, 0.0f, 1.0f));
}

} // namespace tile_ambience
