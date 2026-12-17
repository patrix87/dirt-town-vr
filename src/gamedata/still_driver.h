// still_driver.h - keeping the driver of a cab still, by changing the game's own settings as it reads them.
// The game's cab camera is on the driver's head. With these it stays in one place above the seat, at the height the
// game has for each machine, also new and modded ones.
#pragma once

namespace dtvr::gamedata {

// Both before the game reads its data.

// The head neither turns nor leans with the view. The view itself still turns.
void holdDriverHead();

// The seat does not bounce.
void holdDriverSeat();

}  // namespace dtvr::gamedata
