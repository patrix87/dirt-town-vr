// look_around_test.cpp - looking around with the mouse and a gamepad, in a cab and outside.
#include "test.h"
#include "stereo/game_camera.h"
#include "stereo/look_around.h"
#include "stereo/look_input.h"
#include "stereo/steady_tilt.h"

using dtvr::stereo::GameCamera;
using dtvr::stereo::LookAround;
using dtvr::stereo::LookInput;

namespace {

constexpr double kTolerance = 1e-4;
constexpr double kFrameTime = 1.0 / 144.0;  // seconds
constexpr double kStep = 0.01;              // radians the game turns its camera in a frame
constexpr double kBend = 0.004;             // radians a bending loader turns it, about 33 degrees a second
constexpr int kFrames = 50;
constexpr int kAfter = 5;  // frames in which the game's camera comes to rest after the stick
constexpr int kLong = 500;
constexpr double kManyCounts = 10.0;  // of the mouse
constexpr int kRest = 30;             // frames, until the game's camera is at rest for certain

// The game in a cab.
struct Cab {
    LookAround look;
    LookInput input;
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
            look.update(game, GameCamera{}, input, 1.0 + count * kFrameTime);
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
        cab.input.mouseMoved(2.0, 1.0);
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
    cab.input.stickRight(1.0);
    cab.input.stickRight(0.0);  // a second gamepad that nobody touches
    cab.frames(kFrames, kStep, 0.0);
    cab.input.stickRight(0.0);
    cab.frames(kAfter, kStep, 0.0);
    cab.frames(kRest, 0.0, 0.0);
    CHECK_NEAR(cab.shownYaw(), (kFrames + kAfter) * kStep, kTolerance);
}

TEST(view_turns_with_the_d_pad) {
    Cab cab;
    cab.frames(1, 0.0, 0.0);
    cab.input.sideButton(false);
    cab.input.sideButton(true);  // the game reads each direction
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
    constexpr double kAtMost = 0.12;  // radians, 7 degrees, until it is clear what the stick does
    Cab cab;
    cab.frames(kRest, 0.0, 0.0);
    cab.input.stickDown(1.0);
    cab.frames(kLong, kBend, 0.0);
    const double turned = cab.shownYaw();
    CHECK_NEAR(turned, kAtMost, kAtMost);
    cab.input.stickDown(0.0);
    cab.input.stickRight(1.0);
    cab.frames(kFrames, kBend, 0.0);  // still the bucket
    CHECK_NEAR(cab.shownYaw(), turned, kAtMost);
    cab.input.stickDown(1.0);
    cab.frames(kFrames, kStep, -kStep * 0.5);  // the camera tilts: the stick looks around again
    CHECK_NEAR(cab.shownPitch(), -kFrames * kStep * 0.5, kStep);
}

TEST(left_stick_looks_ahead_once_for_each_push) {
    LookInput input;
    input.leftStickIn(true);
    input.leftStickIn(false);  // a second gamepad
    CHECK(input.looksAhead());
    input.leftStickIn(true);
    CHECK(!input.looksAhead());  // still in
    input.leftStickIn(false);
    CHECK(!input.looksAhead());
    input.leftStickIn(true);
    CHECK(input.looksAhead());
}

TEST(stick_keeps_what_it_does_on_rough_ground) {
    constexpr double kTremble = 0.0005;  // radians in a frame, there and back
    constexpr int kFewFrames = 20;       // before the game's camera starts to follow the stick
    Cab cab;
    cab.frames(kRest, 0.0, 0.0);
    cab.input.stickDown(1.0);
    cab.frames(kFewFrames, 0.0, 0.0);
    CHECK(cab.input.stickLooks());
    cab.frames(kFrames, 0.0, -kStep * 0.5);
    CHECK(cab.input.stickLooks());
    cab.frames(kLong, 0.0, 0.0);
    CHECK(!cab.input.stickLooks());
    for (int i = 0; i < kLong; i++) {
        cab.frames(1, 0.0, i % 2 == 0 ? kTremble : -kTremble);
        CHECK(!cab.input.stickLooks());
    }
}

TEST(looking_sideways_does_not_tilt_the_view) {
    Cab cab;
    cab.frames(1, 0.0, 0.0);
    for (int i = 0; i < kFrames; i++) {
        cab.input.mouseMoved(kManyCounts, 1.0);  // a hand is not quite steady
        cab.frames(1, kStep, kStep);
    }
    CHECK_NEAR(cab.shownYaw(), kFrames * kStep, kTolerance);
    CHECK_NEAR(cab.shownPitch(), 0.0, kTolerance);
    cab.frames(kRest, 0.0, 0.0);
    cab.input.stickRight(1.0);
    cab.frames(kFrames, 0.0, kStep);
    CHECK_NEAR(cab.shownPitch(), 0.0, kTolerance);
}

TEST(ground_does_not_tilt_the_view_outside_a_cab) {
    constexpr float kRestPitch = -0.2f;
    constexpr float kGroundTilt = 0.005f;  // radians in a frame
    GameCamera game;
    game.pitch = kRestPitch;
    LookInput input;
    dtvr::stereo::SteadyTilt tilt;
    int count = 0;
    const auto frame = [&](float tilted) {
        game.pitch += tilted;
        count++;
        return static_cast<double>(tilt.update(game, input, count * kFrameTime).pitch);
    };
    frame(0.0f);
    for (int i = 0; i < kFrames; i++) {
        CHECK_NEAR(frame(kGroundTilt), kRestPitch, kTolerance);
    }
    // The player tilts the view: it follows, and closes up to the game's camera.
    for (int i = 0; i < kLong; i++) {
        input.mouseMoved(0.0, 1.0);
        frame(i % 2 == 0 ? kGroundTilt : -kGroundTilt);
    }
    CHECK_NEAR(frame(0.0f), game.pitch, 0.01);
    // Another camera, such as a machine's: its tilt counts at once.
    constexpr double kElsewhere = 10.0;  // metres
    game.position[0] += kElsewhere;
    CHECK_NEAR(frame(kGroundTilt), game.pitch, kTolerance);
}
