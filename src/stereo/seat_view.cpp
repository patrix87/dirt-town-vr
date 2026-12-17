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

constexpr double kStanding = 0.2;  // metres per second; below it, the head's movement would hide the machine's

double speedBetween(const Vector3 &from, const Vector3 &into, double seconds) {
    const Vector3 way = into - from;
    return seconds > 0.0 ? std::sqrt(dot(way, way)) / seconds : 0.0;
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
    // Only then is the driver's head sure to look straight ahead: later the mouse may have turned it aside.
    // In the first frames after getting in, the game's camera is up to 7 cm from where it then stays (recorded
    // 2026-12-16; it was right after 3 frames at 144 per second).
    constexpr double kSettling = 0.1;  // seconds
    if (now - boardedAt_ < kSettling) {
        eyes_ = last_->head;
    }
    const Pose seat = before_ ? seatAfter(*before_, *last_, camera_.place, now) : last_->seat;
    const Vector3 place = seat.place + rotate(seat.turn, eyes_);
    GameCamera fixed = game;
    fixed.position = {place.x, place.y, place.z, game.position[3]};
    turnTo(fixed, seat.turn);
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
        // The game leaves the driver out when the player looks away from it. Until it is back, the seat of a standing
        // machine stays, and that of a moving one goes with the game's camera.
        frame = Frame{.camera = camera_, .seat = last_->seat, .head = last_->head, .time = now_};
        if (before_ && speedBetween(before_->seat.place, last_->seat.place, last_->time - before_->time) >= kStanding) {
            frame->seat.turn = camera_.turn * inverse(last_->camera.turn) * last_->seat.turn;
            frame->seat.place = camera_.place - rotate(frame->seat.turn, last_->head);
        }
    } else {
        leave();
        return;
    }
    if (!last_) {
        boardedAt_ = now_;
        eyes_ = frame->head;  // in case the next frame is long after this one
    }
    before_ = last_;
    last_ = frame;
}

// The game tells the driver's place only after the view of the same frame, so it has to be worked out. The seat goes on
// as it did between the last two frames. How far it got in this one, the clock tells only roughly: the game's frames
// are not evenly long. Its camera tells it better, but is on the head, which the mouse moves in steps of up to 25 mm,
// so only what it moved along the machine's way counts. Replayed with recordings of 2026-12-16, with the mouse moving:
// right to 0.02 mm in 95 of 100 frames while parked, and to 0.8 mm and 0.02 degrees while driving at up to 10 m/s.
Pose SeatView::seatAfter(const Frame &before, const Frame &last, const Vector3 &camera, double now) {
    constexpr double kMostSteps = 3.0;  // after a frame that took long
    const double time = last.time - before.time;
    if (time <= 0.0) {
        return last.seat;
    }
    const Vector3 step = last.seat.place - before.seat.place;
    const Rotation turning = last.seat.turn * inverse(before.seat.turn);
    const double byClock = std::clamp((now - last.time) / time, 0.0, kMostSteps);
    const Rotation turnByClock = scaled(turning, byClock) * last.seat.turn;
    if (speedBetween(before.seat.place, last.seat.place, time) < kStanding) {
        return {.place = last.seat.place + step * byClock, .turn = turnByClock};
    }
    const double length = std::sqrt(dot(step, step));
    const Vector3 ahead = step * (1.0 / length);
    const auto wayWith = [&](const Rotation &turn) {
        return dot(ahead, camera - rotate(turn, last.head) - last.seat.place);
    };
    const double steps = std::clamp(wayWith(turnByClock) / length, 0.0, kMostSteps);
    const Rotation turn = scaled(turning, steps) * last.seat.turn;
    return {.place = last.seat.place + rotate(turning, ahead) * wayWith(turn), .turn = turn};
}

void SeatView::leave() {
    last_.reset();
    before_.reset();
}

}  // namespace dtvr::stereo
