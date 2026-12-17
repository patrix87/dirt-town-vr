// look_around.h - where the player looks in a cab with the mouse, a gamepad or the arrow keys, on top of the headset.
// The view turns as far as the game turns its own camera, so the player's sensitivity, inverted axes and the game's
// limits all count. But only while the player does it: a bending loader turns the game's camera by itself.
#pragma once
#include <optional>
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class LookAround {
  public:
    // The mouse has moved to look around.
    void mouseMoved() {
        mouse_ = true;
    }

    // The right stick, as the game reads it: -1 to 1, right and down are positive. Of several gamepads, the one that is
    // used counts.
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

    // Whether the stick looks around, as far as the game's camera tells: the game can give it to a control instead.
    bool stickLooks() const {
        return stickLooks_;
    }

    // For each frame in a cab: the game's camera, and the view fixed to the seat. now: seconds.
    void update(const GameCamera &game, const GameCamera &seat, double now);

    // Straight ahead again.
    void center() {
        yaw_ = 0.0;
        pitch_ = 0.0;
    }

    // Out of the cab.
    void leave();

    // The camera turned as the player looks, in the same place.
    GameCamera turned(const GameCamera &camera) const;

  private:
    // One direction of the stick: the farthest the game has read in a frame, until it reads it again.
    class Axis {
      public:
        void read(double value);

        void endFrame() {
            fresh_ = false;
        }

        double value() const {
            return value_;
        }

      private:
        double value_ = 0.0;
        bool fresh_ = false;  // read in this frame
    };

    void followStick(double tilted, double now);

    Axis stickRight_;
    Axis stickDown_;
    Axis buttons_;
    std::optional<double> headYaw_;  // of the game's camera against the seat in the last frame, radians
    double headPitch_ = 0.0;
    double lookedAt_ = 0.0;           // when the player last did, seconds
    std::optional<double> pushedAt_;  // since when the stick is up or down and the camera does not tilt

    double yaw_ = 0.0;    // radians, positive to the right
    double pitch_ = 0.0;  // radians, positive upwards
    bool mouse_ = false;  // moved since the last frame
    bool stickLooks_ = true;
};

}  // namespace dtvr::stereo
