// seat_test.cpp - the view fixed to the driver's seat: finding the driver, and keeping still while the head moves.
#include "test.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <optional>
#include <span>
#include "stereo/driver_figure.h"
#include "stereo/seat_view.h"

using dtvr::Pose;
using dtvr::Rotation;
using dtvr::Vector3;
using dtvr::stereo::DriverFigure;
using dtvr::stereo::GameCamera;
using dtvr::stereo::SeatView;

namespace {

constexpr double kTolerance = 1e-4;
constexpr int kFramesOfLoading = 100;
constexpr int kSettled = 20;  // frames; the head settles after getting in
constexpr GameCamera kCabCamera{.position = {},
                                .yaw = 0.0f,
                                .pitch = 0.0f,
                                .fovDegrees = 80.0f,
                                .roll = 0.0f,
                                .nearM = 0.05f,
                                .farM = 2000.0f,
                                .padding = {}};
constexpr double kFrameTime = 1.0 / 144.0;            // seconds
constexpr Vector3 kHead{0.0, 1.09, 0.035};            // from the seat, in its axes: the large loader's, as recorded
constexpr Vector3 kHeadAside{0.12, 1.05, -0.08};      // the driver looks to the side
constexpr Vector3 kHeadAtFirst{0.025, 1.074, 0.025};  // in the first frames after getting in, as recorded
constexpr double kBendOfTheWay = 0.001;  // metres a turning machine leaves its straight way by, in one frame
constexpr Vector3 kParked{188.5, 32.0, 164.2};

double distance(const Vector3 &lhs, const Vector3 &rhs) {
    return std::sqrt(dot(lhs - rhs, lhs - rhs));
}

double angleBetween(const Rotation &lhs, const Rotation &rhs) {
    const Rotation between = inverse(lhs) * rhs;
    return 2.0 * std::asin(std::min(1.0, distance({between.x, between.y, between.z}, {})));
}

GameCamera cameraAt(const Vector3 &place, const Rotation &turn) {
    GameCamera camera = kCabCamera;
    camera.position = {place.x, place.y, place.z, 0.0};
    turnTo(camera, turn);
    return camera;
}

// The game in a cab: where the seat is, where the driver's head is on it and where it looks.
struct Cab {
    SeatView view;
    int frame = 0;

    GameCamera draw(const Pose &seat, const Vector3 &head, const Rotation &look, bool driverDrawn = true) {
        const GameCamera game = cameraAt(seat.place + rotate(seat.turn, head), seat.turn * look);
        const GameCamera shown = view.camera(game, true, frame * kFrameTime);
        view.drawn(driverDrawn ? std::optional(seat) : std::nullopt);
        frame++;
        return shown;
    }
};

// What the game gives its shaders for a figure, from this eye.
void drawFigure(DriverFigure &figure, const Vector3 &eye, const Pose &seat) {
    constexpr std::size_t kObjectFloats = 60;
    constexpr std::size_t kJointFloats = 1280;
    constexpr std::size_t kModelAt = 16;
    std::array<float, kObjectFloats> object{};
    dtvr::Matrix4 model = dtvr::rotationMatrix(seat.turn * dtvr::aboutUp(std::numbers::pi));  // it looks along its z
    const Vector3 place = seat.place - eye;
    const std::array<float, 3> narrow{static_cast<float>(place.x), static_cast<float>(place.y),
                                      static_cast<float>(place.z)};
    std::ranges::copy(narrow, model.end() - 4);
    std::ranges::copy(model, object.begin() + kModelAt);
    figure.constants(object);
    const std::array<float, kJointFloats> joints{};
    figure.constants(joints);
}

}  // namespace

TEST(rotation_is_found_from_its_axes) {
    for (const double yaw : {0.0, 1.0, 2.5, std::numbers::pi, -2.0}) {
        for (const double pitch : {0.0, 0.7, -1.4}) {
            for (const double roll : {0.0, 2.0, -3.0}) {
                const Rotation turn = dtvr::aboutUp(yaw) * dtvr::aboutRight(pitch) * dtvr::aboutBack(roll);
                const Rotation found = dtvr::rotationToAxes(
                    rotate(turn, {1.0, 0.0, 0.0}), rotate(turn, {0.0, 1.0, 0.0}), rotate(turn, {0.0, 0.0, 1.0}));
                CHECK_NEAR(angleBetween(turn, found), 0.0, kTolerance);
            }
        }
    }
}

TEST(driver_is_the_figure_with_its_head_at_the_camera) {
    const Pose seat{.place = kParked, .turn = dtvr::aboutUp(1.9) * dtvr::aboutRight(0.2)};
    const Pose passenger{.place = seat.place + rotate(seat.turn, {0.5, 0.0, 0.0}), .turn = seat.turn};
    const Pose walker{.place = seat.place + Vector3{3.0, -1.0, 2.0}, .turn = {}};
    const Vector3 head = seat.place + rotate(seat.turn, kHead);
    const Vector3 eye = head + Vector3{0.03, 0.01, -0.02};
    DriverFigure figure;
    figure.eyeStarted(eye, head);
    drawFigure(figure, eye, walker);
    CHECK(!figure.driver());
    drawFigure(figure, eye, passenger);
    drawFigure(figure, eye, seat);
    drawFigure(figure, eye, passenger);
    CHECK(figure.driver().has_value());
    const Pose found = figure.driver().value_or(Pose{});
    CHECK_NEAR(distance(found.place, seat.place), 0.0, kTolerance);
    CHECK_NEAR(angleBetween(found.turn, seat.turn), 0.0, kTolerance);
    figure.eyeStarted(eye, head);
    CHECK(!figure.driver());
}

TEST(seat_view_keeps_still_while_the_head_moves) {
    const Pose seat{.place = kParked, .turn = dtvr::aboutUp(0.4)};
    const Rotation rest = dtvr::aboutRight(-0.157);
    Cab cab;
    cab.draw(seat, kHead, rest);
    CHECK(!cab.view.isFixed());  // the driver has not been seen before
    const Vector3 eyes = seat.place + rotate(seat.turn, kHead);
    for (int i = 0; i < kSettled; i++) {
        cab.draw(seat, kHead, rest);
    }
    constexpr int kFrames = 100;
    for (int i = 0; i < kFrames; i++) {  // the mouse
        constexpr double kStep = 0.02;
        const Vector3 head = kHead + (kHeadAside - kHead) * std::sin(i * kStep);
        const GameCamera shown = cab.draw(seat, head, dtvr::aboutUp(i * kStep) * rest);
        CHECK(cab.view.isFixed());
        CHECK_NEAR(distance(placeOf(shown), eyes), 0.0, kTolerance);
        CHECK_NEAR(angleBetween(turnOf(shown), seat.turn), 0.0, kTolerance);
    }
    cab.draw(seat, kHeadAside, rest);
    CHECK_NEAR(distance(placeOf(cab.draw(seat, kHeadAside, rest)), eyes), 0.0, kTolerance);
}

TEST(seat_view_waits_for_the_head_to_settle) {
    const Pose seat{.place = kParked, .turn = {}};
    Cab cab;
    for (int i = 0; i < 3; i++) {
        cab.draw(seat, kHeadAtFirst, {});
    }
    for (int i = 0; i < kSettled; i++) {
        cab.draw(seat, kHead, {});
    }
    const GameCamera shown = cab.draw(seat, kHeadAside, {});
    CHECK_NEAR(distance(placeOf(shown), seat.place + kHead), 0.0, kTolerance);
}

TEST(seat_view_has_its_place_after_a_long_frame) {
    const Pose seat{.place = kParked, .turn = {}};
    Cab cab;
    cab.draw(seat, kHead, {});
    cab.frame += kFramesOfLoading;
    CHECK_NEAR(distance(placeOf(cab.draw(seat, kHead, {})), seat.place + kHead), 0.0, kTolerance);
}

TEST(seat_view_goes_with_the_machine) {
    constexpr double kSpeed = 10.0;   // metres per second
    constexpr double kTurning = 1.2;  // radians per second
    constexpr double kOneStepOfTurn = 0.0002;
    Cab cab;
    constexpr int kFrames = 200;
    for (int i = 0; i < kFrames; i++) {
        const double time = i * kFrameTime;
        const Rotation turn = dtvr::aboutUp(kTurning * time) * dtvr::aboutRight(0.3);
        const Pose seat{.place = kParked + Vector3{kSpeed * time, 0.5 * time, 0.0}, .turn = turn};
        const GameCamera shown = cab.draw(seat, kHead, dtvr::aboutUp(0.35));  // the view turned to the tool
        if (i > 2) {
            CHECK_NEAR(distance(placeOf(shown), seat.place + rotate(turn, kHead)), 0.0, kBendOfTheWay);
            CHECK_NEAR(angleBetween(turnOf(shown), turn), 0.0, kOneStepOfTurn);
        }
    }
}

TEST(seat_view_drives_on_while_the_head_moves) {
    constexpr double kSpeed = 8.0;  // metres per second
    constexpr int kFrames = 200;
    Cab cab;
    for (int i = 0; i < kFrames; i++) {
        // The game moves the head in steps, aside and up: not along the way. Its frames are not evenly long.
        const Vector3 head = i <= kSettled || i / 4 % 2 == 0 ? kHead : kHead + Vector3{0.02, 0.01, 0.0};
        const double time = (i + (i % 3) * 0.2) * kFrameTime;
        const Pose seat{.place = kParked + Vector3{0.0, 0.0, -kSpeed * time}, .turn = {}};
        const GameCamera shown = cab.draw(seat, head, {});
        if (i > kSettled) {
            CHECK_NEAR(distance(placeOf(shown), seat.place + kHead), 0.0, kTolerance);
        }
    }
}

TEST(seat_view_lasts_while_the_driver_is_out_of_sight) {
    const Rotation rest = dtvr::aboutRight(-0.157);
    Cab cab;
    constexpr int kFrames = 50;
    for (int i = 0; i < kFrames; i++) {
        constexpr double kStep = 0.05;  // metres
        const Pose seat{.place = kParked + Vector3{0.0, 0.0, kStep * i}, .turn = dtvr::aboutUp(0.01 * i)};
        const GameCamera shown = cab.draw(seat, kHead, rest, i < 5);
        if (i > 2) {
            CHECK_NEAR(distance(placeOf(shown), seat.place + rotate(seat.turn, kHead)), 0.0, kBendOfTheWay);
            CHECK_NEAR(angleBetween(turnOf(shown), seat.turn), 0.0, kTolerance);
        }
    }
}

TEST(seat_view_ends_outside_the_cab) {
    const Pose seat{.place = kParked, .turn = {}};
    Cab cab;
    cab.draw(seat, kHead, {});
    cab.draw(seat, kHead, {});
    CHECK(cab.view.isFixed());
    // The camera jumps behind the machine; the near distance says so only a moment later.
    constexpr Vector3 kBehind{0.0, 4.0, 9.0};
    constexpr float kOutsideNear = 0.3f;
    GameCamera behind = cameraAt(kParked + kBehind, {});
    behind.nearM = kOutsideNear;
    const GameCamera shown = cab.view.camera(behind, true, 1.0);
    CHECK(!cab.view.isFixed());
    CHECK(distance(placeOf(shown), placeOf(behind)) == 0.0);
    cab.view.drawn(std::nullopt);
    cab.view.camera(behind, true, 1.0 + kFrameTime);
    CHECK(!cab.view.isFixed());
}
