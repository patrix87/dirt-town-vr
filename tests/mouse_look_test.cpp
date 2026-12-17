// mouse_look_test.cpp - turning the view in a cab with the mouse.
#include "test.h"
#include "stereo/game_camera.h"
#include "stereo/mouse_look.h"

using dtvr::stereo::GameCamera;
using dtvr::stereo::MouseLook;

namespace {

constexpr double kTolerance = 1e-4;
constexpr double kPerCount = 0.002;  // radians the game turns for one count
constexpr float kRestPitch = -0.157f;
constexpr int kFrames = 100;
constexpr double kCounts = 8.0;  // of the mouse in a frame

// The game in a cab: its camera follows the mouse, and the mod is told of both.
struct Cab {
    MouseLook look;
    double yaw = 0.0;
    double pitch = kRestPitch;

    void frame(double right, double down, double bend = 0.0, double share = 1.0) {
        yaw += right * kPerCount * share + bend;
        pitch -= down * kPerCount * share;
        GameCamera game;
        game.yaw = static_cast<float>(yaw);
        game.pitch = static_cast<float>(pitch);
        look.update(right, down, game, GameCamera{});
    }

    GameCamera shown() const {
        return look.turned(GameCamera{});
    }
};

}  // namespace

TEST(mouse_turns_the_view_as_far_as_the_game) {
    Cab cab;
    cab.frame(0.0, 0.0);
    for (int i = 0; i < kFrames; i++) {
        cab.frame(kCounts, 2.0);
    }
    CHECK_NEAR(cab.shown().yaw, kFrames * kCounts * kPerCount, kTolerance * 10.0);
    CHECK_NEAR(cab.shown().pitch, -kFrames * 2.0 * kPerCount, kTolerance * 10.0);
    CHECK(cab.shown().position == GameCamera{}.position);
    cab.look.center();
    CHECK_NEAR(cab.shown().yaw, 0.0, kTolerance);
    CHECK_NEAR(cab.shown().pitch, 0.0, kTolerance);
}

TEST(machine_does_not_turn_the_view) {
    constexpr double kBend = 0.0015;  // radians in a frame, about 12 degrees a second
    Cab cab;
    cab.frame(0.0, 0.0);
    for (int i = 0; i < kFrames; i++) {
        cab.frame(i % 2 == 0 ? kCounts : -kCounts, 0.0);
    }
    for (int i = 0; i < kFrames; i++) {
        cab.frame(0.0, 0.0, kBend);  // the mouse is still
    }
    CHECK_NEAR(cab.shown().yaw, 0.0, kTolerance);
    for (int i = 0; i < kFrames; i++) {
        cab.frame(i % 2 == 0 ? kCounts : -kCounts, 0.0, kBend);  // there and back
    }
    constexpr double kHardlySeen = 0.01;
    CHECK_NEAR(cab.shown().yaw, 0.0, kHardlySeen);
}

TEST(mouse_on_a_control_does_not_turn_the_view) {
    Cab cab;
    cab.frame(0.0, 0.0);
    cab.frame(kCounts, kCounts);
    const float yaw = cab.shown().yaw;
    for (int i = 0; i < kFrames; i++) {
        cab.frame(kCounts, kCounts, 0.0, 0.0);  // the game's camera does not follow
    }
    CHECK(cab.shown().yaw == yaw);
}

TEST(mouse_follows_a_change_of_the_sensitivity) {
    constexpr double kFaster = 4.0;
    constexpr int kMany = 400;
    Cab cab;
    cab.frame(0.0, 0.0);
    for (int i = 0; i < kMany; i++) {
        cab.frame(i % 2 == 0 ? kCounts : -kCounts, 0.0);
    }
    for (int i = 0; i < kMany; i++) {
        cab.frame(i % 2 == 0 ? kCounts : -kCounts, 0.0, 0.0, kFaster);
    }
    const float before = cab.shown().yaw;
    cab.frame(kCounts, 0.0, 0.0, kFaster);
    CHECK_NEAR(cab.shown().yaw - before, kCounts * kPerCount * kFaster, kTolerance * 10.0);
}
