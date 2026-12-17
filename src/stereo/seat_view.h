// seat_view.h - a view from a fixed place above the driver's seat, that looks where the seat does.
// The game's own cab camera is on the driver's head, which the mouse turns and slides, and which breathes. Some
// machines also turn it towards their tool. None of that moves this view.
#pragma once
#include <optional>
#include "common/geometry.h"
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class SeatView {
  public:
    // The camera to draw a frame with. seat: in that frame, when the player is in a cab with a driver; without it, the
    // camera is the game's own. now: seconds.
    GameCamera camera(const GameCamera &game, const std::optional<Pose> &seat, double now);

    // Whether the last camera was on the seat.
    bool isFixed() const {
        return boardedAt_.has_value();
    }

  private:
    std::optional<double> boardedAt_;  // when the player got into this cab
    Vector3 eyes_;                     // the view's place, in the seat's axes
};

}  // namespace dtvr::stereo
