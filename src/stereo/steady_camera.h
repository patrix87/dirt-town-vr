// steady_camera.h - the game's camera without the leaning the player does not want.
#pragma once
#include <optional>
#include "stereo/game_camera.h"

namespace dtvr::stereo {

// Whether this is the game's camera in a cab: its near distance is 0.05 m there and 0.3 m elsewhere (found by
// DirtTownVR).
bool isCabCamera(const GameCamera &camera);

// Whether the player looks out of a cab. The game uses the other near distance for a moment when its camera is
// recentered and on hard bumps, so having left the cab counts once it has lasted.
class CabView {
  public:
    // For each frame: the game's camera, and the time in seconds.
    bool update(const GameCamera &camera, double now);

  private:
    bool inCab_ = false;
    std::optional<double> leftAt_;  // since when the camera says otherwise
};

// With a level horizon: the view never leans to the side, and one that is fixed to the seat does not tilt forward or
// back either. Other views keep the tilt: their camera moves when the player looks up or down, and a level view would
// only slide.
GameCamera withLevelHorizon(const GameCamera &camera, bool fixedToSeat);

}  // namespace dtvr::stereo
