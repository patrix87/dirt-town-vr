// seat_view.cpp - the direction of the seat, from one frame to the next.
#include "stereo/seat_view.h"
#include "stereo/steady_camera.h"

namespace dtvr::stereo {

GameCamera SeatView::camera(const GameCamera &game, bool inCab) {
    cameraBefore_ = camera_;
    camera_ = turnOf(game);
    cabCamera_ = isCabCamera(game);
    inCab_ = inCab;
    fixed_ = inCab && seat_;
    GameCamera result = game;
    if (inCab && seat_) {
        turnTo(result, *seat_);
    }
    return result;
}

void SeatView::drawn(const std::optional<Pose> &driver) {
    if (inCab_ && driver) {
        seat_ = driver->turn;
    } else if (inCab_ && seat_ && cabCamera_) {
        // The game leaves the driver out when the player looks away from it: until it is back, the seat turns with the
        // game's camera.
        seat_ = camera_ * inverse(cameraBefore_) * *seat_;
    } else {
        seat_.reset();
    }
}

}  // namespace dtvr::stereo
