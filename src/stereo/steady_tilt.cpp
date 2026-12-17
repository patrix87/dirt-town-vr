// steady_tilt.cpp - leaving out the tilts of the game's camera that the player did not ask for.
#include "stereo/steady_tilt.h"
#include <algorithm>
#include <cmath>

namespace dtvr::stereo {

GameCamera SteadyTilt::update(const GameCamera &game, LookInput &input, double now) {
    constexpr double kJump = 2.0;       // metres in a frame: another camera
    constexpr double kMostApart = 0.5;  // radians; further, and the player's figure would leave the picture
    constexpr double kCloser = 0.5;     // of what the player tilts
    constexpr double kSteepest = 1.5;   // radians
    const Frame frame{.place = placeOf(game), .pitch = game.pitch};
    const Vector3 moved = last_ ? frame.place - last_->place : Vector3{};
    if (!last_ || dot(moved, moved) > kJump * kJump) {
        last_ = frame;
        apart_ = 0.0;
        input.restart();
        return game;
    }
    const double tilted = frame.pitch - last_->pitch;
    if (input.update(frame.pitch, tilted, now).tilts) {
        // The player tilts the view: it goes half as far again, or half as far, until it is back at the game's camera.
        const double closer = std::min(std::fabs(apart_), std::fabs(tilted) * kCloser);
        apart_ -= std::copysign(closer, apart_);
    } else {
        apart_ = std::clamp(apart_ - tilted, -kMostApart, kMostApart);
    }
    last_ = frame;
    GameCamera steady = game;
    steady.pitch = static_cast<float>(std::clamp(frame.pitch + apart_, -kSteepest, kSteepest));
    return steady;
}

}  // namespace dtvr::stereo
