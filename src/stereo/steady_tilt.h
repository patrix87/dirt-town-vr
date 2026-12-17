// steady_tilt.h - outside a cab, a camera that tilts only when the player tilts it.
// The game also tilts its third person camera to keep it out of the ground, which is unpleasant in a headset.
#pragma once
#include <optional>
#include "stereo/game_camera.h"
#include "stereo/look_input.h"

namespace dtvr::stereo {

class SteadyTilt {
  public:
    // For each frame outside a cab: the camera to draw it with. now: seconds.
    GameCamera update(const GameCamera &game, LookInput &input, double now);

    // Into a cab.
    void leave() {
        last_.reset();
    }

  private:
    struct Frame {
        Vector3 place;
        double pitch = 0.0;  // radians
        double time = 0.0;   // seconds
    };

    std::optional<Frame> last_;  // of the game's camera
    double apart_ = 0.0;         // the view's pitch over that of the game's camera, radians
};

}  // namespace dtvr::stereo
