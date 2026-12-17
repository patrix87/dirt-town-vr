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
constexpr Vector3 kHead{0.0, 1.09, 0.035};  // from the seat, in its axes: the large loader's, as recorded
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

TEST(seat_view_looks_where_the_seat_does) {
    const Rotation seat = dtvr::aboutUp(0.4) * dtvr::aboutBack(0.1);
    const GameCamera game = cameraAt(kParked, seat * dtvr::aboutUp(0.35) * dtvr::aboutRight(-0.157));
    SeatView view;
    CHECK_NEAR(angleBetween(turnOf(view.camera(game, true)), turnOf(game)), 0.0, kTolerance);
    CHECK(!view.isFixed());  // the driver has not been seen before
    view.drawn(Pose{.place = kParked - kHead, .turn = seat});
    const GameCamera shown = view.camera(game, true);
    CHECK(view.isFixed());
    CHECK_NEAR(angleBetween(turnOf(shown), seat), 0.0, kTolerance);
    CHECK(shown.position == game.position);
}

TEST(seat_view_turns_on_while_the_driver_is_out_of_sight) {
    const Rotation look = dtvr::aboutRight(-0.157);
    SeatView view;
    view.camera(cameraAt(kParked, look), true);
    view.drawn(Pose{.place = kParked - kHead, .turn = {}});
    const Rotation turned = dtvr::aboutUp(0.2);
    view.camera(cameraAt(kParked, turned * look), true);
    view.drawn(std::nullopt);
    CHECK_NEAR(angleBetween(turnOf(view.camera(cameraAt(kParked, turned * look), true)), turned), 0.0, kTolerance);
}

TEST(seat_view_ends_outside_the_cab) {
    SeatView view;
    view.camera(cameraAt(kParked, {}), true);
    view.drawn(Pose{.place = kParked - kHead, .turn = {}});
    // The camera is behind the machine; that the cab is left counts only a moment later.
    constexpr float kOutsideNear = 0.3f;
    GameCamera behind = cameraAt(kParked, dtvr::aboutUp(1.0));
    behind.nearM = kOutsideNear;
    view.camera(behind, true);
    view.drawn(std::nullopt);
    CHECK_NEAR(angleBetween(turnOf(view.camera(behind, true)), turnOf(behind)), 0.0, kTolerance);
    CHECK(!view.isFixed());
}
