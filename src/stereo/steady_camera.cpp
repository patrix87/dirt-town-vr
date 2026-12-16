// steady_camera.cpp - telling a cab from other views, and levelling the camera.
#include "stereo/steady_camera.h"

namespace dtvr::stereo {

bool CabView::update(double nearM, double now) {
    constexpr double kCabBelow = 0.15;  // metres, between the two distances
    constexpr double kLasting = 0.3;    // seconds
    const bool seen = nearM < kCabBelow;
    if (seen == inCab_ || !started_) {
        started_ = true;
        inCab_ = seen;
        changedAt_.reset();
        return inCab_;
    }
    if (!changedAt_) {
        changedAt_ = now;
    }
    if (now - *changedAt_ >= kLasting) {
        inCab_ = seen;
        changedAt_.reset();
    }
    return inCab_;
}

GameCamera withLevelHorizon(const GameCamera &game, bool inCab) {
    GameCamera level = game;
    level.roll = 0.0f;
    if (inCab) {
        level.pitch = 0.0f;
    }
    return level;
}

}  // namespace dtvr::stereo
