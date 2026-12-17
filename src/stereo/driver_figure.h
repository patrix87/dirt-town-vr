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

class DriverFigure {
  public:
    // The game begins to draw an eye, from this place. The game's own camera is on the driver's head. Both in the
    // world, metres.
    void eyeStarted(const Vector3 &eye, const Vector3 &gameCamera);

    // The shader constants the game gives while it draws the eye.
    void constants(std::span<const float> data);

    // The driver seen in this eye: the place between the hips and the seat, in the world, turned as the seat is, with
    // -z ahead. Nothing when no figure has its head at the game's camera.
    const std::optional<Pose> &driver() const {
        return driver_;
    }

  private:
    static constexpr std::size_t kObjectFloats = 60;  // of an object: first a matrix with the view in it, then its own

    Vector3 eye_;
    Vector3 gameCamera_;
    std::array<float, kObjectFloats> object_{};  // the last one given
    std::optional<Pose> driver_;
    double aside_ = 0.0;  // how far the driver's head is from straight above the seat, metres
};

}  // namespace dtvr::stereo
