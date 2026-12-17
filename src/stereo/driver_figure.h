// driver_figure.h - where the driver of the cab the player looks out of sits, from what the game draws.
// The game draws a figure with one matrix for the whole of it and with its joints apart. The head, the neck and the
// breathing only move joints, so the matrix is the place on the seat: it stayed within 0.0 mm in parked machines while
// the mouse turned the head (recorded 2026-12-16). Nothing here depends on the machine, so mods' machines work too.
#pragma once
#include <array>
#include <optional>
#include <span>
#include "common/geometry.h"

namespace dtvr::stereo {

// How a figure sits or stands, from its place and its own axes, in the world: it looks along the third. Turned as a
// camera is, with -z ahead. Nothing when these are not the axes of a figure.
std::optional<Pose> figurePose(const Vector3 &place, const Vector3 &left, const Vector3 &above, const Vector3 &ahead);

// How far a head is from straight above a seat, metres; nothing when it is not the head of who sits there.
std::optional<double> headAside(const Pose &seat, const Vector3 &head);

class DriverFigure {
  public:
    // The game begins to draw from this place. Its own camera is on the driver's head. Both in the world, metres.
    void started(const Vector3 &from, const Vector3 &gameCamera);

    // The shader constants the game gives while it draws.
    void constants(std::span<const float> data);

    // The driver in what was drawn: the place between the hips and the seat, in the world, turned as the seat is, with
    // -z ahead. Nothing when no figure has its head at the game's camera.
    const std::optional<Pose> &driver() const {
        return driver_;
    }

  private:
    static constexpr std::size_t kObjectFloats = 60;  // of an object: first a matrix with the view in it, then its own

    Vector3 from_;
    Vector3 gameCamera_;
    std::array<float, kObjectFloats> object_{};  // the last one given
    std::optional<Pose> driver_;
    double aside_ = 0.0;  // how far the driver's head is from straight above the seat, metres
};

}  // namespace dtvr::stereo
