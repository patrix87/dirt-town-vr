// seat_view.h - a view fixed to the driver's seat instead of the driver's head.
// The game's camera is on the driver's head, which the mouse turns and slides by tens of centimetres, and which
// breathes. Some machines also turn their cab view towards their tool. This view stays where the driver's eyes were on
// getting in and looks where the seat does.
#pragma once
#include <optional>
#include "common/geometry.h"
#include "stereo/game_camera.h"

namespace dtvr::stereo {

class SeatView {
  public:
    // Before the game draws a frame: the camera to draw it with. The game's own outside a cab, and in a cab whose
    // driver it has not drawn yet. now: seconds.
    GameCamera camera(const GameCamera &game, bool inCab, double now);

    // Whether the last camera was fixed to the seat.
    bool isFixed() const {
        return fixed_;
    }

    // Once the game has drawn the frame: the driver in it, when there was one.
    void drawn(const std::optional<Pose> &driver);

    // Takes the eyes' place anew, from the next frame on.
    void takeEyePlace() {
        eyes_.reset();
    }

  private:
    struct Frame {
        Pose camera;   // the game's, in the world
        Pose seat;     // in the world
        Vector3 head;  // the game's camera, in the seat's axes
        double time = 0.0;
    };

    static Pose seatAfter(const Frame &before, const Frame &last, const Vector3 &camera, double now);
    void leave();

    Pose camera_;  // the game's, in the frame being drawn
    double now_ = 0.0;
    std::optional<Frame> last_;
    std::optional<Frame> before_;
    double boardedAt_ = 0.0;       // when the driver was first seen in this cab
    std::optional<Vector3> eyes_;  // the place the view keeps, in the seat's axes
    bool inCab_ = false;
    bool cabCamera_ = false;  // the game's camera says so itself, in this frame
    bool fixed_ = false;
};

}  // namespace dtvr::stereo
