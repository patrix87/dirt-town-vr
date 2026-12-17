// mouse_look.cpp - from the mouse's counts to the direction the player looks in.
#include "stereo/mouse_look.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace dtvr::stereo {

double MouseLook::Gain::turnFor(double counts, double turned) {
    constexpr double kLeastTurn = 1e-6;   // radians; the game's camera does not follow the mouse now
    constexpr double kRemembered = 0.99;  // of what was learned, with each frame the mouse moves
    constexpr double kDoubted = 0.95;     // the same, when the game does something else
    constexpr double kForgotten = 1.0;    // counts squared
    constexpr double kClose = 0.5;        // how far off the game may be, as a share of the expected turn
    constexpr double kCloseTurn = 0.003;  // and in radians: a loader bending, in one frame
    if (counts == 0.0 || std::fabs(turned) < kLeastTurn) {
        return 0.0;
    }
    if (squares_ > 0.0) {
        const double expected = counts * products_ / squares_;
        if (std::fabs(turned - expected) > std::fabs(expected) * kClose + kCloseTurn) {
            // Not this mouse movement: a limit, or a control the mouse works. Should it go on, what was learned is
            // wrong, as after a change of the sensitivity: it fades, and then starts anew.
            products_ *= kDoubted;
            squares_ *= kDoubted;
            if (squares_ < kForgotten) {
                products_ = 0.0;
                squares_ = 0.0;
            }
            return 0.0;
        }
    }
    products_ = products_ * kRemembered + counts * turned;
    squares_ = squares_ * kRemembered + counts * counts;
    return counts * products_ / squares_;
}

void MouseLook::update(double right, double down, const GameCamera &game, const GameCamera &seat) {
    constexpr double kHighest = 1.4;  // radians
    constexpr double kTurn = 2.0 * std::numbers::pi;
    const Vector3 ahead = rotate(inverse(turnOf(seat)) * turnOf(game), kForward);
    const double headYaw = std::atan2(ahead.x, -ahead.z);
    const double headPitch = std::asin(std::clamp(ahead.y, -1.0, 1.0));
    if (headYaw_ && headPitch_) {
        yaw_ = std::remainder(yaw_ + yawGain_.turnFor(right, std::remainder(headYaw - *headYaw_, kTurn)), kTurn);
        pitch_ = std::clamp(pitch_ + pitchGain_.turnFor(down, headPitch - *headPitch_), -kHighest, kHighest);
    }
    headYaw_ = headYaw;
    headPitch_ = headPitch;
}

GameCamera MouseLook::turned(const GameCamera &camera) const {
    GameCamera looking = camera;
    turnTo(looking, turnOf(camera) * aboutUp(-yaw_) * aboutRight(pitch_));
    return looking;
}

}  // namespace dtvr::stereo
