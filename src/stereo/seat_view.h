// seat_view.h - a view that looks where the driver's seat does, from where the game's camera is.
// The game's cab camera is in one place above the seat (src/gamedata/still_driver.h), but the mouse turns it, and some
// machines turn it towards their tool.
#pragma once
#include <optional>
#include "common/geometry.h"
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class SeatView {
  public:
    // Before the game draws a frame: the camera to draw it with. The game's own outside a cab, and in a cab whose
    // driver it has not drawn yet.
    GameCamera camera(const GameCamera &game, bool inCab);

    // Whether the last camera looked where the seat does.
    bool isFixed() const {
        return fixed_;
    }

    // Once the game has drawn the frame: how the driver in it is turned, when there was one.
    void drawn(const std::optional<Pose> &driver);

  private:
    // As last drawn: the game tells it only after the view of the same frame. A machine turns by less than half a
    // degree in a frame, and evenly, so that cannot be seen.
    std::optional<Rotation> seat_;
    Rotation cameraBefore_;
    Rotation camera_;  // the game's, in the frame being drawn
    bool cabCamera_ = false;
    bool inCab_ = false;
    bool fixed_ = false;
};

}  // namespace dtvr::stereo
