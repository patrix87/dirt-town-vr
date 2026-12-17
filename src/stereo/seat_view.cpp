// seat_view.cpp - the seat's place in a frame the game has not drawn yet, and the camera on it.
#include "stereo/seat_view.h"
#include <algorithm>
#include <cmath>
#include "stereo/steady_camera.h"

namespace dtvr::stereo {
namespace {

// A part of a small rotation, or more than it. The error for a machine's turn in one frame is far below what can be
// seen.
Rotation scaled(const Rotation &step, double factor) {
    const double sign = step.w < 0.0 ? -1.0 : 1.0;
    const Vector3 axis = Vector3{step.x, step.y, step.z} * (sign * factor);
    const double length = std::sqrt(1.0 + dot(axis, axis));
    return {axis.x / length, axis.y / length, axis.z / length, 1.0 / length};
}

}  // namespace

GameCamera SeatView::camera(const GameCamera &game, bool inCab, double now) {
    constexpr double kFarthestInAFrame = 2.0;  // metres; more is another machine or a camera outside
    camera_ = {.place = placeOf(game), .turn = turnOf(game)};
    cabCamera_ = isCabCamera(game);
    now_ = now;
    inCab_ = inCab;
    if (last_) {
        const Vector3 moved = camera_.place - last_->camera.place;
        if (!inCab || dot(moved, moved) > kFarthestInAFrame * kFarthestInAFrame) {
            leave();
        }
    }
    fixed_ = last_.has_value();
    if (!fixed_) {
        return game;
    }
    // In the first frames after getting in, the game's camera is up to 7 cm from where it then stays (recorded
    // 2026-12-16; it was right after 3 frames at 144 per second).
    constexpr double kSettling = 0.1;  // seconds
    if (!eyes_ || now - boardedAt_ < kSettling) {
        eyes_ = last_->head;
    }
    // The game tells the driver's place only after the view of the same frame. Its camera it tells in time, and the
    // head hardly moves on the seat within one frame: with that, the place was right to 0.1 mm in most frames and to
    // 1 to 3 mm in 95 of 100, and the turn to 0.1 degrees (recorded 2026-12-16, driving at up to 10 m/s).
    const Rotation turn = before_ ? turnAfter(*before_, *last_, now) : last_->seat.turn;
    const Vector3 place = camera_.place + rotate(turn, *eyes_ - last_->head);
    GameCamera fixed = game;
    fixed.position = {place.x, place.y, place.z, game.position[3]};
    turnTo(fixed, turn);
    return fixed;
}

void SeatView::drawn(const std::optional<Pose> &driver) {
    if (!inCab_) {
        return;
    }
    std::optional<Frame> frame;
    if (driver) {
        const Vector3 head = rotate(inverse(driver->turn), camera_.place - driver->place);
        frame = Frame{.camera = camera_, .seat = *driver, .head = head, .time = now_};
    } else if (last_ && cabCamera_) {
        // The game leaves the driver out when the player looks away from it. Until it is back, the seat moves and turns
        // with the game's camera.
        const Rotation turn = camera_.turn * inverse(last_->camera.turn) * last_->seat.turn;
        frame = Frame{.camera = camera_,
                      .seat = {.place = camera_.place - rotate(turn, last_->head), .turn = turn},
                      .head = last_->head,
                      .time = now_};
    } else {
        leave();
        return;
    }
    if (!last_) {
        boardedAt_ = now_;
    }
    before_ = last_;
    last_ = frame;
}

// The seat goes on turning as it did between the last two frames.
Rotation SeatView::turnAfter(const Frame &before, const Frame &last, double now) {
    constexpr double kMostSteps = 3.0;  // after a frame that took long
    if (last.time <= before.time) {
        return last.seat.turn;
    }
    const double steps = std::clamp((now - last.time) / (last.time - before.time), 0.0, kMostSteps);
    return scaled(last.seat.turn * inverse(before.seat.turn), steps) * last.seat.turn;
}

void SeatView::leave() {
    last_.reset();
    before_.reset();
    eyes_.reset();
}

}  // namespace dtvr::stereo
