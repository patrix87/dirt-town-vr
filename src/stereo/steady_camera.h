// steady_camera.h - the game's camera without the leaning the player does not want.
#pragma once
#include <optional>
#include "stereo/game_camera.h"

namespace dtvr::stereo {

// Whether the player looks out of a cab. The camera tells: its near distance is 0.05 m there and 0.3 m elsewhere (found
// by DirtTownVR). The game uses the other one for a moment when its camera is recentered and on hard bumps, so a change
// counts once it has lasted.
class CabView {
  public:
    // For each frame: the near distance in metres, and the time in seconds.
    bool update(double nearM, double now);

  private:
    bool inCab_ = false;
    std::optional<double> changedAt_;  // since when the camera says otherwise
    bool started_ = false;
};

// With a level horizon: the view never leans to the side, and in a cab it does not tilt forward or back either. Outside
// a cab the tilt stays: that camera circles its subject when the player looks up or down.
GameCamera withLevelHorizon(const GameCamera &game, bool inCab);

}  // namespace dtvr::stereo
