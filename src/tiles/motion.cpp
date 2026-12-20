#include "tiles/motion.h"

#include "options.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace tile_motion {

namespace {

/// A jump longer than this (in tiles) is shown at once: teleport, fast vehicle.
constexpr auto max_jump = 2.5f;
/// The drawn position never lags more than this (in tiles) behind the real one,
/// so a held movement key does not leave the picture far behind.
constexpr auto max_lag = 1.5f;

auto chebyshev(const tile_offset& o) -> float { return std::max(std::abs(o.x), std::abs(o.y)); }

auto scaled(const tile_offset& o, const float k) -> tile_offset {
    return {.x = o.x * k, .y = o.y * k};
}

/// Offset of @p tr at the time @p now: it goes linearly from `from` to zero.
auto current_offset(
    const motion_track& tr, const motion_clock::time_point now,
    const std::chrono::milliseconds duration) -> tile_offset {
    if (tr.from == tile_offset{} || duration.count() <= 0) { return {}; }
    const auto elapsed = std::chrono::duration<float, std::milli>(now - tr.start).count();
    const auto t = elapsed / static_cast<float>(duration.count());
    if (t >= 1.0f) { return {}; }
    return scaled(tr.from, 1.0f - std::max(t, 0.0f));
}

/// Offset at the start of a slide from @p old_pos (drawn at @p drawn) to @p new_pos.
auto slide_start(
    const tripoint_abs_ms& old_pos, const tile_offset& drawn,
    const tripoint_abs_ms& new_pos) -> tile_offset {
    if (old_pos.z() != new_pos.z()) { return {}; }
    const auto from = tile_offset{
        .x = drawn.x + static_cast<float>(old_pos.x() - new_pos.x()),
        .y = drawn.y + static_cast<float>(old_pos.y() - new_pos.y()),
    };
    const auto len = chebyshev(from);
    if (len > max_jump) { return {}; }
    return len > max_lag ? scaled(from, max_lag / len) : from;
}

} // namespace

auto read_settings() -> motion_settings {
    if (!get_option<bool>("ANIMATIONS")) { return {}; }
    const auto mode = get_option<std::string>("SMOOTH_MOVEMENT");
    const auto camera = mode == "camera" || mode == "all";
    return {
        .camera = camera,
        .creatures = mode == "all",
        .duration = std::chrono::milliseconds(
            camera ? get_option<int>("SMOOTH_MOVEMENT_DURATION") : 0),
    };
}

auto begin_frame(
    motion_tracker& tracker, const motion_clock::time_point now,
    const std::chrono::milliseconds duration) -> void {
    tracker.frame++;
    tracker.now = now;
    tracker.duration = duration;
    std::erase_if(tracker.tracks, [&](const auto& kv) {
        return kv.second.frame + 1 < tracker.frame;
    });
}

auto track(motion_tracker& tracker, const void* key, const tripoint_abs_ms& pos, const bool snap)
    -> tile_offset {
    const auto [it, inserted] = tracker.tracks.try_emplace(
        key,
        motion_track{
            .pos = pos,
            .from = {},
            .start = tracker.now,
            .frame = tracker.frame,
        });
    auto& tr = it->second;
    if (inserted) { return {}; }
    auto drawn = current_offset(tr, tracker.now, tracker.duration);
    if (tr.pos != pos) {
        tr.from = snap ? tile_offset{} : slide_start(tr.pos, drawn, pos);
        tr.pos = pos;
        tr.start = tracker.now;
        drawn = tr.from;
    }
    tr.frame = tracker.frame;
    return drawn;
}

auto is_sliding(const motion_tracker& tracker, const motion_clock::time_point now) -> bool {
    return std::ranges::any_of(tracker.tracks, [&](const auto& kv) {
        return current_offset(kv.second, now, tracker.duration) != tile_offset{};
    });
}

auto camera_tracker() -> motion_tracker& // *NOPAD*
{
    static auto tracker = motion_tracker{};
    return tracker;
}

auto creature_tracker() -> motion_tracker& // *NOPAD*
{
    static auto tracker = motion_tracker{};
    return tracker;
}

auto needs_frames() -> bool {
    const auto now = motion_clock::now();
    return is_sliding(camera_tracker(), now) || is_sliding(creature_tracker(), now);
}

} // namespace tile_motion
