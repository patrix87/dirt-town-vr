// look_around_test.cpp - looking around in a cab with the mouse and the stick.
#include "test.h"
#include "stereo/game_camera.h"
#include "stereo/look_around.h"

using dtvr::stereo::GameCamera;
using dtvr::stereo::LookAround;

namespace {

constexpr double kTolerance = 1e-4;
constexpr double kFrameTime = 1.0 / 144.0;  // seconds
constexpr double kStep = 0.01;              // radians the game turns its camera in a frame
constexpr double kBend = 0.004;             // radians a bending loader turns it, about 33 degrees a second
constexpr int kFrames = 50;
constexpr int kAfter = 5;  // frames in which the game's camera comes to rest after the stick
constexpr int kLong = 500;
constexpr int kRest = 30;  // frames, until the game's camera is at rest for certain

// The game in a cab.
struct Cab {
    LookAround look;
    double yaw = 0.0;
    double pitch = -0.157;  // the game's camera looks down a little at rest
    int count = 0;

    void frames(int number, double turn, double tilt) {
        for (int i = 0; i < number; i++) {
            yaw += turn;
            pitch += tilt;
            GameCamera game;
            game.yaw = static_cast<float>(yaw);
            game.pitch = static_cast<float>(pitch);
            count++;
            look.update(game, GameCamera{}, 1.0 + count * kFrameTime);
        }
    }

    double shownYaw() const {
        return look.turned(GameCamera{}).yaw;
    }

    double shownPitch() const {
        return look.turned(GameCamera{}).pitch;
    }
};

}  // namespace

TEST(view_turns_as_far_as_the_game_with_the_mouse) {
    Cab cab;
    cab.frames(1, 0.0, 0.0);
    CHECK_NEAR(cab.shownPitch(), 0.0, kTolerance);
    for (int i = 0; i < kFrames; i++) {
        cab.look.mouseMoved();
        cab.frames(1, kStep, kStep * 0.5);
    }
    CHECK_NEAR(cab.shownYaw(), kFrames * kStep, kTolerance);
    CHECK_NEAR(cab.shownPitch(), kFrames * kStep * 0.5, kTolerance);
    cab.look.center();
    CHECK_NEAR(cab.shownYaw(), 0.0, kTolerance);
}

TEST(view_turns_as_far_as_the_game_with_the_stick) {
    Cab cab;
    cab.frames(1, 0.0, 0.0);
    cab.look.stickRight(1.0);
    cab.look.stickRight(0.0);  // a second gamepad that nobody touches
    cab.frames(kFrames, kStep, 0.0);
    cab.look.stickRight(0.0);
    cab.frames(kAfter, kStep, 0.0);
    cab.frames(kRest, 0.0, 0.0);
    CHECK_NEAR(cab.shownYaw(), (kFrames + kAfter) * kStep, kTolerance);
}

TEST(view_turns_with_the_d_pad) {
    Cab cab;
    cab.frames(1, 0.0, 0.0);
    cab.look.button(false);
    cab.look.button(true);  // the game reads each direction
    cab.frames(kFrames, kStep, 0.0);
    CHECK_NEAR(cab.shownYaw(), kFrames * kStep, kTolerance);
}

TEST(bending_loader_does_not_turn_the_view) {
    Cab cab;
    cab.frames(kRest, 0.0, 0.0);
    cab.frames(kFrames, kBend, 0.0);
    CHECK_NEAR(cab.shownYaw(), 0.0, kTolerance);
}

TEST(stick_on_the_bucket_does_not_turn_the_view) {
    constexpr double kAtMost = 0.08;  // radians, 5 degrees, until it is clear what the stick does
    Cab cab;
    cab.frames(kRest, 0.0, 0.0);
    cab.look.stickDown(1.0);
    cab.frames(kLong, kBend, 0.0);
    const double turned = cab.shownYaw();
    CHECK_NEAR(turned, kAtMost, kAtMost);
    cab.look.stickDown(0.0);
    cab.look.stickRight(1.0);
    cab.frames(kFrames, kBend, 0.0);  // still the bucket
    CHECK_NEAR(cab.shownYaw(), turned, kAtMost);
    cab.look.stickDown(1.0);
    cab.frames(kFrames, kStep, -kStep * 0.5);  // the camera tilts: the stick looks around again
    CHECK_NEAR(cab.shownPitch(), -kFrames * kStep * 0.5, kStep);
}
