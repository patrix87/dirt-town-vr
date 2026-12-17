// mouse_look_test.cpp - turning the view in a cab with the mouse.
#include "test.h"
#include "stereo/game_camera.h"
#include "stereo/mouse_look.h"

using dtvr::stereo::GameCamera;

TEST(mouse_turns_the_view_in_its_place) {
    constexpr double kTolerance = 1e-4;
    constexpr double kCounts = 100.0;
    constexpr double kTenDegrees = 0.174533;
    GameCamera seat;
    seat.position = {1.0, 2.0, 1.0, 0.0};
    dtvr::stereo::MouseLook look;
    look.moved(kCounts, 0.0);
    CHECK_NEAR(look.turned(seat).yaw, kTenDegrees, kTolerance);
    look.moved(0.0, kCounts);
    CHECK_NEAR(look.turned(seat).pitch, -kTenDegrees, kTolerance);
    CHECK(look.turned(seat).position == seat.position);
    look.center();
    CHECK_NEAR(look.turned(seat).yaw, 0.0, kTolerance);
    CHECK_NEAR(look.turned(seat).pitch, 0.0, kTolerance);
}
