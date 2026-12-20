#pragma once

#include <optional>

/// Volume effects for 2D (top-down) tilesets: smooth light, ambient occlusion
/// at walls and shadows from the sun. The game state does not change; only the
/// picture does.
namespace tile_ambience {

/// What the player has enabled in the options.
struct ambience_settings {
    bool smooth_light = false;
    bool ambient_occlusion = false;
    bool sun_shadows = false;
    /// Strength of occlusion and shadows, 0..1.
    float strength = 0.0f;
};

/// Read the options "SMOOTH_LIGHTING", "AMBIENT_OCCLUSION", "SUN_SHADOWS" and "SHADOW_STRENGTH".
auto read_settings() -> ambience_settings;

/// Shadow from the sun: for each unit of height (in tiles), the shadow goes
/// this far on the ground (y points south).
struct sun_shadow {
    float x = 0.0f;
    float y = 0.0f;
    /// Opacity of the shadow, 0..1.
    float opacity = 0.0f;
};

/// The sun shadow at a time of day.
/// @p day_fraction: 0 at sunrise, 0.5 at noon, 1 at sunset.
/// @p daylight: brightness of the daylight, 0 (night) .. 1 (clear noon).
/// @returns nothing when the sun is too low or too weak to give shadows.
auto sun_shadow_at(float day_fraction, float daylight) -> std::optional<sun_shadow>;

/// Darkness (0 = none .. 1 = black) of a visible tile with apparent light @p light
/// when the player sees down to @p vision_threshold.
auto darkness_for_light(float light, float vision_threshold) -> float;

/// Extra darkness of an unseen tile at the edge of the view, over the darkness of
/// the seen tiles next to it: the view fades out instead of ending in a hard step.
constexpr auto unseen_rim = 0.15f;

} // namespace tile_ambience
