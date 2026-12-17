// mouse_look.cpp - from the mouse's counts to the direction the player looks in.
#include "stereo/mouse_look.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace dtvr::stereo {

void MouseLook::moved(double right, double down) {
    constexpr double kPerCount = 0.1 * std::numbers::pi / 180.0;  // radians
    constexpr double kHighest = 1.4;                              // radians
    yaw_ = std::remainder(yaw_ + right * kPerCount, 2.0 * std::numbers::pi);
    pitch_ = std::clamp(pitch_ - down * kPerCount, -kHighest, kHighest);
}

GameCamera MouseLook::turned(const GameCamera &camera) const {
    GameCamera looking = camera;
    turnTo(looking, turnOf(camera) * aboutUp(-yaw_) * aboutRight(pitch_));
    return looking;
}

}  // namespace dtvr::stereo
