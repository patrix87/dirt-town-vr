// mouse_look.h - turning the view in a cab with the mouse, around the player's eyes.
// The game turns the driver's head with the mouse, and the head slides as it turns. Here the mouse's own movement turns
// the view. The game's camera only tells how far the game would have turned it: with the player's sensitivity, not
// beyond the game's limits, and not while the mouse works a control.
#pragma once
#include <optional>
#include "common/geometry.h"
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class MouseLook {
  public:
    // For each frame in a cab: how far the mouse moved since the last one, as SDL counts it (right and down are
    // positive), the game's camera, and the view fixed to the seat.
    void update(double right, double down, const GameCamera &game, const GameCamera &seat);

    // The view straight ahead again.
    void center() {
        yaw_ = 0.0;
        pitch_ = 0.0;
    }

    // Out of the cab. What was learned about the mouse stays: it is the same in every cab.
    void leave() {
        center();
        headYaw_.reset();
        headPitch_.reset();
    }

    // The camera turned as the player looks.
    GameCamera turned(const GameCamera &camera) const;

  private:
    // How far the game turns its camera for one count of the mouse: the best line through what it did so far, so a
    // loader that bends at the same time hardly matters.
    class Gain {
      public:
        // The turn for these counts, in radians. turned: what the game's camera did.
        double turnFor(double counts, double turned);

      private:
        double products_ = 0.0;
        double squares_ = 0.0;
    };

    Gain yawGain_;
    Gain pitchGain_;
    std::optional<double> headYaw_;  // of the game's camera against the seat, in the last frame, radians
    std::optional<double> headPitch_;
    double yaw_ = 0.0;    // radians, positive to the right
    double pitch_ = 0.0;  // radians, positive upwards
};

}  // namespace dtvr::stereo
