// mouse_look.h - turning the view in a cab with the mouse.
#pragma once
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class MouseLook {
  public:
    // The mouse has moved: by SDL's counts, right and down are positive.
    void moved(double right, double down);

    // Straight ahead again.
    void center() {
        yaw_ = 0.0;
        pitch_ = 0.0;
    }

    // The camera turned as the player looks, in the same place.
    GameCamera turned(const GameCamera &camera) const;

  private:
    double yaw_ = 0.0;    // radians, positive to the right
    double pitch_ = 0.0;  // radians, positive upwards
};

}  // namespace dtvr::stereo
