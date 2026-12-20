#pragma once

#include "coordinates.h"

#include <chrono>
#include <cstdint>
#include <unordered_map>

/// Smooth movement on the tile map: the camera and creatures slide from tile to tile
/// instead of jumping. The game state does not change; only the drawn position lags
/// a short time behind the real one.
namespace tile_motion {

using motion_clock = std::chrono::steady_clock;

/// What the player has enabled in the options.
struct motion_settings {
    bool camera = false;
    bool creatures = false;
    std::chrono::milliseconds duration{0};
};

/// Read the options "SMOOTH_MOVEMENT" and "SMOOTH_MOVEMENT_DURATION".
auto read_settings() -> motion_settings;

/// Offset in tiles from where an object is to where it is drawn.
struct tile_offset {
    float x = 0.0f;
    float y = 0.0f;
    auto operator<=>(const tile_offset&) const = default; // *NOPAD*
};

/// Moving state of one object.
struct motion_track {
    /// Real position at the last frame.
    tripoint_abs_ms pos;
    /// Offset at the start of the current slide, relative to @ref pos.
    tile_offset from;
    motion_clock::time_point start;
    /// Number of the last frame that saw the object.
    uint64_t frame = 0;
};

/// Slides of a group of objects (the camera, the creatures on the map).
struct motion_tracker {
    std::unordered_map<const void*, motion_track> tracks;
    /// Number of the current frame.
    uint64_t frame = 0;
    motion_clock::time_point now;
    std::chrono::milliseconds duration{0};
};

/// Start a new frame: all objects are reported again during the frame.
/// Objects not reported in the previous frame are forgotten.
auto begin_frame(
    motion_tracker& tracker, motion_clock::time_point now,
    std::chrono::milliseconds duration) -> void;

/// Report that object @p key is at @p pos in this frame.
/// @p snap: do not slide (the object moves with a vehicle, teleported and so on).
/// @returns the offset (in tiles) from @p pos to where the object is to be drawn.
auto track(motion_tracker& tracker, const void* key, const tripoint_abs_ms& pos, bool snap)
    -> tile_offset;

/// True while an object of @p tracker still slides.
auto is_sliding(const motion_tracker& tracker, motion_clock::time_point now) -> bool;

/// Trackers of the main map.
auto camera_tracker() -> motion_tracker&;   // *NOPAD*
auto creature_tracker() -> motion_tracker&; // *NOPAD*

/// True while the main map must be redrawn often to show a slide.
auto needs_frames() -> bool;

} // namespace tile_motion
