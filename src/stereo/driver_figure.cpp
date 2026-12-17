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

std::optional<Pose> figurePose(const Vector3 &place, const Vector3 &left, const Vector3 &above, const Vector3 &ahead) {
    constexpr double kTolerance = 0.01;
    const auto isUnit = [](const Vector3 &axis) {
        return std::fabs(dot(axis, axis) - 1.0) < kTolerance;
    };
    if (!isUnit(left) || !isUnit(above) || !isUnit(ahead)) {
        return std::nullopt;
    }
    return Pose{.place = place, .turn = rotationToAxes(left * -1.0, above, ahead * -1.0)};
}

std::optional<double> headAside(const Pose &seat, const Vector3 &head) {
    // In seven machines the head was 0.9 to 1.6 m above the seat, and up to 0.4 m beside when the driver looked back.
    constexpr double kLowest = 0.5;
    constexpr double kHighest = 2.0;
    constexpr double kFarthestAside = 0.6;
    const Vector3 above = rotate(seat.turn, {0.0, 1.0, 0.0});
    const Vector3 toHead = head - seat.place;
    const double height = dot(toHead, above);
    const Vector3 beside = toHead - above * height;
    const double aside = std::sqrt(dot(beside, beside));
    if (height < kLowest || height > kHighest || aside > kFarthestAside) {
        return std::nullopt;
    }
    return aside;
}

void DriverFigure::started(const Vector3 &from, const Vector3 &gameCamera) {
    from_ = from;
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
    const std::span model = std::span<const float>(object_).subspan(kModelAt);
    // The game's matrices are relative to where it draws from.
    const auto figure = figurePose(from_ + column(model, 3), column(model, 0), column(model, 1), column(model, 2));
    const auto aside = figure ? headAside(*figure, gameCamera_) : std::nullopt;
    if (aside && (!driver_ || *aside < aside_)) {  // a passenger sits further aside
        aside_ = *aside;
        driver_ = figure;
    }
}

}  // namespace dtvr::stereo
