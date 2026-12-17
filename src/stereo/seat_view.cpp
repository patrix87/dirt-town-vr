// seat_view.cpp - the camera above the seat.
#include "stereo/seat_view.h"

namespace dtvr::stereo {

GameCamera SeatView::camera(const GameCamera &game, const std::optional<Pose> &seat, double now) {
    if (!seat) {
        boardedAt_.reset();
        return game;
    }
    if (!boardedAt_) {
        boardedAt_ = now;
    }
    // The height above the seat is the game's, as it differs between machines: 0.9 to 1.6 m. It is taken from the
    // driver on getting in, who looks straight ahead then. In the first frames the game's camera is up to 7 cm from
    // where it then stays (recorded 2026-12-16; it was right after 3 frames at 144 per second).
    constexpr double kSettling = 0.1;  // seconds
    if (now - *boardedAt_ <= kSettling) {
        eyes_ = rotate(inverse(seat->turn), placeOf(game) - seat->place);
    }
    const Vector3 place = seat->place + rotate(seat->turn, eyes_);
    GameCamera fixed = game;
    fixed.position = {place.x, place.y, place.z, game.position[3]};
    turnTo(fixed, seat->turn);
    return fixed;
}

}  // namespace dtvr::stereo
