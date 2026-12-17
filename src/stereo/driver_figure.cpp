// driver_figure.cpp - picking the driver among the figures the game draws.
#include "stereo/driver_figure.h"
#include <algorithm>
#include <cmath>
#include <cstddef>

namespace dtvr::stereo {
namespace {

constexpr std::size_t kJointFloats = 1280;  // 80 matrices: only figures have them
constexpr std::size_t kModelAt = 16;        // the object's matrix in its block, by columns
constexpr std::size_t kColumn = 4;

Vector3 column(std::span<const float> matrix, std::size_t index) {
    const std::span values = matrix.subspan(index * kColumn, 3);
    return {values[0], values[1], values[2]};
}

}  // namespace

void DriverFigure::eyeStarted(const Vector3 &eye, const Vector3 &gameCamera) {
    eye_ = eye;
    gameCamera_ = gameCamera;
    object_ = {};
    driver_.reset();
}

void DriverFigure::constants(std::span<const float> data) {
    if (data.size() == object_.size()) {
        std::ranges::copy(data, object_.begin());
        return;
    }
    if (data.size() != kJointFloats) {
        return;
    }
    // Where the head can be above the seat and beside it, metres. In seven machines it was 0.9 to 1.6 above, and up to
    // 0.4 beside when the driver looked back. A passenger sits further aside, and the nearest one counts.
    constexpr double kLowest = 0.5;
    constexpr double kHighest = 2.0;
    constexpr double kFarthestAside = 0.6;
    constexpr double kUnitTolerance = 0.01;
    const std::span model = std::span<const float>(object_).subspan(kModelAt);
    const Vector3 left = column(model, 0);  // the figure looks along its own z
    const Vector3 above = column(model, 1);
    const Vector3 ahead = column(model, 2);
    if (std::fabs(dot(above, above) - 1.0) > kUnitTolerance || std::fabs(dot(ahead, ahead) - 1.0) > kUnitTolerance) {
        return;
    }
    const Vector3 place = eye_ + column(model, 3);  // the game's matrices are relative to the eye
    const Vector3 toHead = gameCamera_ - place;
    const double height = dot(toHead, above);
    const Vector3 beside = toHead - above * height;
    const double aside = std::sqrt(dot(beside, beside));
    if (height < kLowest || height > kHighest || aside > kFarthestAside || (driver_ && aside >= aside_)) {
        return;
    }
    aside_ = aside;
    driver_ = Pose{.place = place, .turn = rotationToAxes(left * -1.0, above, ahead * -1.0)};
}

}  // namespace dtvr::stereo
