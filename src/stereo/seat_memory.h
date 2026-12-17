// seat_memory.h - the driver's seat from the game's memory, before the game draws.
// The game draws a figure from a list of its own, which has the figure's place and turn. The mod looks for the place it
// knows from the drawing, sees whether it is right before each drawing, and then reads it there. No address or order is
// built in, only how the two are laid out. Where that is not found, the caller has to go on asking the renderer.
// Runs on the game's render thread.
#pragma once
#include <cstdint>
#include <optional>
#include <vector>
#include "common/geometry.h"

namespace dtvr::stereo {

class SeatMemory {
  public:
    // Before the game draws a frame: the seat, once it is known where to read it. gameCamera: in the world, metres; the
    // driver's head is there.
    std::optional<Pose> read(const Vector3 &gameCamera);

    // The seat in the same frame, when the renderer had to be asked. Looks for it in a part of the memory.
    void learn(const Pose &seat);

    // The seat the game has drawn in the same frame: a place that was read wrongly is not read again.
    void check(const Pose &drawn);

    // The player is in no cab. Places stay, as the next cab's driver may be in the same ones.
    void leave();

  private:
    struct Place {
        std::uint64_t address = 0;
        std::optional<Pose> seat;  // read there before this frame
        int confirmed = 0;         // frames in which it was right while the seat moved
    };

    void keepRight(const Pose &seat);
    void search(const Pose &seat);
    void searchPart(std::uint64_t from, std::size_t size, const Pose &seat);

    std::vector<Place> places_;
    std::vector<double> part_;  // a copy of the memory being searched
    std::uint64_t searchedTo_ = 0;
    int searches_ = 0;           // of all the memory, since something was found
    std::optional<Pose> known_;  // the seat in the frame before
    bool reading_ = false;       // the last seat came from here
};

}  // namespace dtvr::stereo
