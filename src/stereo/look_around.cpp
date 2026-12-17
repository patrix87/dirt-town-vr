// look_around.cpp - telling the player's looking around from the machine's own turning of the camera.
#include "stereo/look_around.h"
#include <algorithm>
#include <cmath>
#include <numbers>
#include <utility>

namespace dtvr::stereo {

void LookAround::Axis::read(double value) {
    if (!fresh_ || std::fabs(value) > std::fabs(value_)) {
        value_ = value;
    }
    fresh_ = true;
}

// No machine tilts the game's camera against the seat by itself. So when the stick is up or down and the camera does
// not tilt, the stick works a control.
void LookAround::followStick(double tilted, double now) {
    constexpr double kPushed = 0.5;     // of the stick's way: well past the game's dead zone
    constexpr double kTilts = 2e-4;     // radians in a frame
    constexpr double kSurelyNot = 0.1;  // seconds
    if (std::fabs(stickDown_.value()) < kPushed) {
        pushedAt_.reset();
    } else if (std::fabs(tilted) > kTilts) {
        stickLooks_ = true;
        pushedAt_.reset();
    } else if (!pushedAt_) {
        pushedAt_ = now;
    } else if (now - *pushedAt_ > kSurelyNot) {
        stickLooks_ = false;
    }
}

void LookAround::update(const GameCamera &game, const GameCamera &seat, double now) {
    constexpr double kTouched = 0.1;   // of the stick's way
    constexpr double kLasting = 0.15;  // seconds; the game's camera comes to rest a little after the player does
    constexpr double kHighest = 1.4;   // radians
    constexpr double kTurn = 2.0 * std::numbers::pi;
    const Vector3 ahead = rotate(inverse(turnOf(seat)) * turnOf(game), kForward);
    const double headYaw = std::atan2(ahead.x, -ahead.z);
    const double headPitch = std::asin(std::clamp(ahead.y, -1.0, 1.0));
    const double turned = headYaw_ ? std::remainder(headYaw - *headYaw_, kTurn) : 0.0;
    const double tilted = headYaw_ ? headPitch - headPitch_ : 0.0;
    headYaw_ = headYaw;
    headPitch_ = headPitch;

    const bool mouse = std::exchange(mouse_, false);
    if (!mouse && buttons_.value() == 0.0) {  // those tilt the camera too
        followStick(tilted, now);
    }
    const bool stick = std::max(std::fabs(stickRight_.value()), std::fabs(stickDown_.value())) > kTouched;
    stickRight_.endFrame();
    stickDown_.endFrame();
    const bool button = buttons_.value() != 0.0;
    buttons_.endFrame();
    if (mouse || button || (stick && stickLooks_)) {
        lookedAt_ = now;
    }
    if (now - lookedAt_ <= kLasting) {
        yaw_ = std::remainder(yaw_ + turned, kTurn);
        pitch_ = std::clamp(pitch_ + tilted, -kHighest, kHighest);
    }
}

void LookAround::leave() {
    center();
    headYaw_.reset();
    pushedAt_.reset();
    stickLooks_ = true;
}

GameCamera LookAround::turned(const GameCamera &camera) const {
    GameCamera looking = camera;
    turnTo(looking, turnOf(camera) * aboutUp(-yaw_) * aboutRight(pitch_));
    return looking;
}

}  // namespace dtvr::stereo
