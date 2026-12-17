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
constexpr GameCamera kCabCamera{.position = {},
                                .yaw = 0.0f,
                                .pitch = 0.0f,
                                .fovDegrees = 80.0f,
                                .roll = 0.0f,
                                .nearM = 0.05f,
                                .farM = 2000.0f,
                                .padding = {}};
constexpr Vector3 kHead{0.0, 1.09, 0.035};            // from the seat, in its axes: the large loader's, as recorded
constexpr Vector3 kHeadAside{0.12, 1.05, -0.08};      // the driver looks to the side
constexpr Vector3 kHeadAtFirst{0.025, 1.074, 0.025};  // in the first frames after getting in, as recorded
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

// What the game gives its shaders for a figure, from this camera.
void drawFigure(DriverFigure &figure, const Vector3 &camera, const Pose &seat) {
    constexpr std::size_t kObjectFloats = 60;
    constexpr std::size_t kJointFloats = 1280;
    constexpr std::size_t kModelAt = 16;
    std::array<float, kObjectFloats> object{};
    dtvr::Matrix4 model = dtvr::rotationMatrix(seat.turn * dtvr::aboutUp(std::numbers::pi));  // it looks along its z
    const Vector3 place = seat.place - camera;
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
    figure.started(eye, head);
    drawFigure(figure, eye, walker);
    CHECK(!figure.driver());
    drawFigure(figure, eye, passenger);
    drawFigure(figure, eye, seat);
    drawFigure(figure, eye, passenger);
    CHECK(figure.driver().has_value());
    const Pose found = figure.driver().value_or(Pose{});
    CHECK_NEAR(distance(found.place, seat.place), 0.0, kTolerance);
    CHECK_NEAR(angleBetween(found.turn, seat.turn), 0.0, kTolerance);
    figure.started(eye, head);
    CHECK(!figure.driver());
}

TEST(seat_view_stays_above_the_seat) {
    constexpr double kFrameTime = 1.0 / 144.0;  // seconds
    constexpr double kSpeed = 5.0;              // metres per second
    constexpr int kFrames = 200;
    constexpr int kLooksAround = 100;  // the frame from which the driver does
    SeatView view;
    for (int i = 0; i < kFrames; i++) {
        const double time = i * kFrameTime;
        const Pose seat{.place = kParked + Vector3{kSpeed * time, 0.0, time}, .turn = dtvr::aboutUp(time)};
        const Vector3 head = i < kLooksAround ? kHead : kHeadAside;
        const Rotation look = dtvr::aboutUp(i < kLooksAround ? 0.0 : 2.0);
        const GameCamera shown =
            view.camera(cameraAt(seat.place + rotate(seat.turn, head), seat.turn * look), seat, time);
        CHECK(view.isFixed());
        CHECK_NEAR(distance(placeOf(shown), seat.place + rotate(seat.turn, kHead)), 0.0, kTolerance);
        CHECK_NEAR(angleBetween(turnOf(shown), seat.turn), 0.0, kTolerance);
    }
}

TEST(seat_view_waits_for_the_head_to_settle) {
    constexpr double kSoon = 0.05;  // seconds
    const Pose seat{.place = kParked, .turn = {}};
    SeatView view;
    view.camera(cameraAt(kParked + kHeadAtFirst, {}), seat, 0.0);
    view.camera(cameraAt(kParked + kHead, {}), seat, kSoon);
    const GameCamera shown = view.camera(cameraAt(kParked + kHeadAside, {}), seat, 1.0);
    CHECK_NEAR(distance(placeOf(shown), kParked + kHead), 0.0, kTolerance);
}

TEST(seat_view_is_the_game_camera_without_a_seat) {
    const GameCamera game = cameraAt(kParked, dtvr::aboutUp(1.0));
    SeatView view;
    view.camera(game, Pose{.place = kParked - kHead, .turn = {}}, 0.0);
    const GameCamera shown = view.camera(game, std::nullopt, 1.0);
    CHECK(!view.isFixed());
    CHECK(shown.position == game.position && shown.yaw == game.yaw);
}
