// seat_recorder.h - a measurement, not for players: how the driver's place and the game's camera move in a cab.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <span>
#include <string>
#include "stereo/game_camera.h"

namespace dtvr::stereo {

// Writes DirtTownVR-seat.csv beside the mod. Render thread only.
class SeatRecorder {
  public:
    // The game's own camera, and the one the eye is drawn with: the places in the constants are relative to that one.
    void eyeStarted(const GameCamera &game, const GameCamera &eye, bool inCab, double now);
    void eyeEnded();

    // Shader constants of the eye, as the game gives them; viewSeen: after the view block.
    void constants(std::span<const float> data, bool viewSeen);

  private:
    static constexpr std::size_t kObjectFloats = 60;   // the block of a single object
    static constexpr std::size_t kJointFloats = 1280;  // the block of a figure's bones

    void write(std::span<const float> joints, bool viewSeen);

    std::ofstream file_;
    std::string start_;  // of this eye's lines
    std::uint64_t frame_ = 0;
    std::uint32_t order_ = 0;                  // of the constants in this eye
    std::uint32_t figures_ = 0;                // written for this eye
    std::array<float, kObjectFloats> last_{};  // the last object's
    bool opened_ = false;
    bool active_ = false;
};

}  // namespace dtvr::stereo
