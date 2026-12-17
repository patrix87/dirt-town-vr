// look_input.cpp - telling the player's looking around from what else the same stick does.
#include "stereo/look_input.h"
#include <algorithm>
#include <cmath>
#include <utility>

namespace dtvr::stereo {

void LookInput::Reading::read(double value) {
    if (!fresh_ || std::fabs(value) > std::fabs(value_)) {
        value_ = value;
    }
    fresh_ = true;
}

// No machine tilts the game's cab camera against the seat by itself. So when the stick is up or down and the camera
// does not tilt, the stick works a control. Judged by how far the camera has tilted over a while, as single frames
// mislead: it starts late, stops at the game's limits, and trembles on rough ground.
void LookInput::followStick(double down, double tilted, double now) {
    constexpr double kPushed = 0.5;      // of the stick's way: well past the game's dead zone
    constexpr double kWhile = 0.25;      // seconds
    constexpr double kFollows = 0.01;    // radians over that while, about half a degree
    constexpr double kTrembles = 0.002;  // radians
    if (std::fabs(down) < kPushed) {
        pushedAt_.reset();
        return;
    }
    if (!pushedAt_) {
        pushedAt_ = now;
        tiltedSince_ = 0.0;
    }
    tiltedSince_ += tilted;
    if (std::fabs(tiltedSince_) > kFollows) {
        stickLooks_ = true;
    } else if (now - *pushedAt_ < kWhile) {
        return;
    } else if (std::fabs(tiltedSince_) < kTrembles) {
        stickLooks_ = false;
    }
    pushedAt_ = now;
    tiltedSince_ = 0.0;
}

bool LookInput::update(double tilted, double now) {
    constexpr double kTouched = 0.1;   // of the stick's way
    constexpr double kLasting = 0.15;  // seconds; the game's camera comes to rest a little after the player does
    const double right = stickRight_.take();
    const double down = stickDown_.take();
    const bool others = std::exchange(mouse_, false) || buttons_.take() != 0.0;
    if (!others) {  // those tilt the camera too
        followStick(down, tilted, now);
    }
    if (others || (stickLooks_ && std::max(std::fabs(right), std::fabs(down)) > kTouched)) {
        lookedAt_ = now;
    }
    return lookedAt_ && now - *lookedAt_ <= kLasting;
}

bool LookInput::looksAhead() {
    const bool isIn = leftStick_.take() != 0.0;
    return !std::exchange(leftStickWasIn_, isIn) && isIn;
}

void LookInput::restart() {
    pushedAt_.reset();
    lookedAt_.reset();
    stickLooks_ = true;
}

}  // namespace dtvr::stereo
