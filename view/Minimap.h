#pragma once

#include "mealkit/core/Math.h"
#include "mealkit/core/Reflect.h"

#include <cmath>

// Minimap (docs/index.md): turns world positions into places on a small map widget. View only: nothing here is simulation state,
// never goes into the hash, and may use sin/cos and sqrt freely. The game reads positions from its state, calls place() per
// marker each frame and puts the results in a view model list that assets/ui/minimap.ui binds to.
//
// Plane: positions are (x, z) of the world seen from above. With rotate off, the top of the map is +z (north) and +x is to the
// right. With rotate on, the top of the map is where `heading` points: heading is the angle in radians from +z towards +x,
// so a pawn facing +z has heading 0 and one facing +x has heading pi/2.
namespace minimap {

using mealkit::f32;
using mealkit::u32;
using mealkit::Vec2;

constexpr f32 kPi = 3.14159265358979f;

MEALKIT_STRUCT(Setup) {
    MEALKIT_VIEW_FIELD(f32, mapSize, 200.0f, "Map widget size (logical units)|range=32..1024");
    MEALKIT_VIEW_FIELD(f32, range, 40.0f, "World distance from the center to the edge|range=1..100000");
    MEALKIT_VIEW_FIELD(bool, rotate, false, "Top of the map follows the heading");
    MEALKIT_VIEW_FIELD(bool, circle, true, "Round map (square when off)");
    MEALKIT_VIEW_FIELD(bool, edgeMarks, true, "Markers outside the range stick to the edge");
    MEALKIT_VIEW_FIELD(f32, margin, 8.0f, "Space kept between a marker's center and the edge|range=0..100");
};

// One marker, filled by place(). `offsetX/offsetY` move the marker from the map center (logical units, `offsetField`).
MEALKIT_STRUCT(Mark) {
    MEALKIT_VIEW_FIELD(f32, offsetX, 0.0f, "Offset from the center, right");
    MEALKIT_VIEW_FIELD(f32, offsetY, 0.0f, "Offset from the center, down");
    MEALKIT_VIEW_FIELD(bool, shown, false, "Draw it");
    MEALKIT_VIEW_FIELD(bool, atEdge, false, "Out of range, stuck to the edge");
    MEALKIT_VIEW_FIELD(f32, opacity, 1.0f, "Opacity (dimmer at the edge)");
    MEALKIT_VIEW_FIELD(mealkit::Color, color, {}, "Marker color");
};

// A picture of the whole level behind the markers (north-up maps only: the picture cannot turn)
MEALKIT_STRUCT(Backdrop) {
    MEALKIT_VIEW_FIELD(f32, offsetX, 0.0f, "Offset from the center, right");
    MEALKIT_VIEW_FIELD(f32, offsetY, 0.0f, "Offset from the center, down");
    MEALKIT_VIEW_FIELD(f32, scale, 1.0f, "Scale of the picture (1 = as laid out)");
};

inline f32 pixelsPerUnit(const Setup& s) { return s.range > 0.0f ? (s.mapSize * 0.5f) / s.range : 0.0f; }

// Where a world position (x, z) lands relative to the map center, in logical units (right, down). Not clamped.
inline Vec2 project(const Setup& s, Vec2 focus, f32 heading, Vec2 world) {
    f32 dx = world.x - focus.x;
    f32 dz = world.y - focus.y;
    if (s.rotate) {
        const f32 sn = std::sin(heading);
        const f32 cs = std::cos(heading);
        const f32 right = dx * cs - dz * sn;
        const f32 up = dx * sn + dz * cs;
        dx = right;
        dz = up;
    }
    const f32 k = pixelsPerUnit(s);
    return {dx * k, -dz * k};
}

// Fills `out` for a marker at `world`. Returns whether it is shown. Out of range: stuck to the edge when edgeMarks, hidden otherwise.
inline bool place(const Setup& s, Vec2 focus, f32 heading, Vec2 world, Mark& out) {
    Vec2 p = project(s, focus, heading, world);
    const f32 limit = std::fmax(s.mapSize * 0.5f - s.margin, 0.0f);
    // circle: distance from the center, square: the larger axis
    const f32 reach = s.circle ? std::sqrt(p.x * p.x + p.y * p.y) : std::fmax(std::fabs(p.x), std::fabs(p.y));
    const bool outside = reach > limit;
    out.atEdge = false;
    out.opacity = 1.0f;
    if (outside) {
        if (!s.edgeMarks || reach <= 0.0f) {
            out.shown = false;
            return false;
        }
        const f32 shrink = limit / reach; // keeps the direction
        p = {p.x * shrink, p.y * shrink};
        out.atEdge = true;
        out.opacity = 0.6f;
    }
    out.offsetX = p.x;
    out.offsetY = p.y;
    out.shown = true;
    return true;
}

// Where the "N" letter goes on the ring (use it when the map rotates; offsets from the center, at `radius` logical units)
inline Vec2 northOffset(const Setup& s, f32 heading, f32 radius) {
    const Vec2 p = project(s, {0.0f, 0.0f}, heading, {0.0f, 1.0f}); // one unit north of the focus
    const f32 length = std::sqrt(p.x * p.x + p.y * p.y);
    return length > 0.0f ? Vec2{p.x / length * radius, p.y / length * radius} : Vec2{0.0f, -radius};
}

// Places a picture of the level. The level covers `levelSize` world units (x, z) around `levelCenter`, the picture is
// `imageSize` logical units wide and tall as laid out (an `image` node with `scaleField`, centered in the map). North-up only.
inline void backdrop(const Setup& s, Vec2 focus, Vec2 levelCenter, Vec2 levelSize, Vec2 imageSize, Backdrop& out) {
    const f32 k = pixelsPerUnit(s);
    out.offsetX = (levelCenter.x - focus.x) * k;
    out.offsetY = -(levelCenter.y - focus.y) * k;
    out.scale = imageSize.x > 0.0f ? levelSize.x * k / imageSize.x : 1.0f;
}

} // namespace minimap
