// look_input.h - whether the player is looking around with the mouse, a gamepad or the arrow keys.
// The game's camera also moves by itself: a bending loader turns it, the ground tilts it. The view only follows what
// the player does.
#pragma once
#include <optional>

namespace dtvr::stereo {

class LookInput {
  public:
    // The mouse has moved to look around.
    void mouseMoved() {
        mouse_ = true;
    }

    // The right stick, as the game reads it: -1 to 1, right and down are positive. Of several gamepads, the one that is
    // used counts, here and below.
    void stickRight(double value) {
        stickRight_.read(value);
    }

    void stickDown(double value) {
        stickDown_.read(value);
    }

    // Whether one of the buttons the game looks around with is down: the d-pad, as in an excavator, or an arrow key.
    void button(bool down) {
        buttons_.read(down ? 1.0 : 0.0);
    }

    // Whether the left stick is pushed in: the game's button to look ahead again.
    void leftStickIn(bool down) {
        leftStick_.read(down ? 1.0 : 0.0);
    }

    // For each frame. tilted: how far the game's camera has tilted since the last one, radians. now: seconds. Whether
    // the player looks around.
    bool update(double tilted, double now);

    // Whether the left stick was pushed in, once for each time. To be asked every frame.
    bool looksAhead();

    // Whether the right stick looks around, as far as the game's camera tells: the game can give it to a control.
    bool stickLooks() const {
        return stickLooks_;
    }

    // Another camera: what the stick does there is not known yet.
    void restart();

  private:
    // The farthest the game has read something in a frame, until it reads it again.
    class Reading {
      public:
        void read(double value);

        // The value in this frame, which ends with it.
        double take() {
            fresh_ = false;
            return value_;
        }

      private:
        double value_ = 0.0;
        bool fresh_ = false;  // read in this frame
    };

    void followStick(double down, double tilted, double now);

    Reading stickRight_;
    Reading stickDown_;
    Reading buttons_;
    Reading leftStick_;
    std::optional<double> lookedAt_;  // when the player last did, seconds
    std::optional<double> pushedAt_;  // since when the stick is up or down and watched
    double tiltedSince_ = 0.0;        // the camera, radians
    bool mouse_ = false;              // moved since the last frame
    bool stickLooks_ = true;
    bool leftStickWasIn_ = false;
};

}  // namespace dtvr::stereo
