// cursor_image.cpp - drawing the arrow from the distance of each pixel to its edge, so the edge is smooth.
#include "ui/cursor_image.h"
#include <algorithm>
#include <cmath>
#include <limits>

namespace dtvr::ui {
namespace {

// All in parts of the picture's side.
struct Point {
    double x = 0.0;
    double y = 0.0;
};

constexpr double kOutline = 0.045;  // wide, inside the arrow's edge

// The usual arrow, clockwise from its tip.
constexpr std::array<Point, 7> kArrow{{{kCursorTip, kCursorTip},
                                       {0.67, 0.63},
                                       {0.42, 0.65},
                                       {0.56, 0.93},
                                       {0.42, 0.98},
                                       {0.29, 0.70},
                                       {kCursorTip, 0.88}}};

double distanceToLine(const Point &point, const Point &start, const Point &end) {
    const Point along{.x = end.x - start.x, .y = end.y - start.y};
    const Point from{.x = point.x - start.x, .y = point.y - start.y};
    const double part =
        std::clamp((from.x * along.x + from.y * along.y) / (along.x * along.x + along.y * along.y), 0.0, 1.0);
    return std::hypot(from.x - along.x * part, from.y - along.y * part);
}

// Positive inside the arrow.
double depthInArrow(const Point &point) {
    double nearest = std::numeric_limits<double>::max();
    bool inside = false;
    for (std::size_t i = 0; i < kArrow.size(); i++) {
        const Point &start = kArrow.at(i);
        const Point &end = kArrow.at((i + 1) % kArrow.size());
        nearest = std::min(nearest, distanceToLine(point, start, end));
        // A point is inside when a line from it to the right crosses the edge an odd number of times.
        const bool crossesHeight = (start.y > point.y) != (end.y > point.y);
        if (crossesHeight && point.x < start.x + (end.x - start.x) * (point.y - start.y) / (end.y - start.y)) {
            inside = !inside;
        }
    }
    return inside ? nearest : -nearest;
}

// How much of a pixel is further in than the edge, from how far its middle is.
std::uint8_t coverage(double depth) {
    constexpr double kFull = 255.0;
    return static_cast<std::uint8_t>(
        std::lround(std::clamp(depth * static_cast<double>(kCursorPixels) + 0.5, 0.0, 1.0) * kFull));
}

}  // namespace

CursorImage cursorImage() {
    CursorImage image{};
    for (std::size_t i = 0; i < image.size(); i += 4) {
        const std::size_t column = i / 4 % kCursorPixels;
        const std::size_t row = i / 4 / kCursorPixels;
        const double depth = depthInArrow({.x = (static_cast<double>(column) + 0.5) / kCursorPixels,
                                           .y = (static_cast<double>(row) + 0.5) / kCursorPixels});
        const std::uint8_t white = coverage(depth - kOutline);
        image.at(i) = white;
        image.at(i + 1) = white;
        image.at(i + 2) = white;
        image.at(i + 3) = coverage(depth);
    }
    return image;
}

}  // namespace dtvr::ui
