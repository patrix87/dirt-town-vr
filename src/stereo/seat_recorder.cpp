// seat_recorder.cpp - one line for each figure near the camera, in each frame.
#include "stereo/seat_recorder.h"
#include <algorithm>
#include <format>
#include "mod/log.h"
#include "mod/module_paths.h"

namespace dtvr::stereo {
namespace {

constexpr std::size_t kModelAt = 16;       // the object's matrix in its block, after the one with the view in it
constexpr std::size_t kPlaceAt = 12;       // in a matrix by columns
constexpr std::uint32_t kMostFigures = 8;  // for each eye
constexpr double kNearM = 4.0;

std::string numbers(std::span<const float> values) {
    std::string text;
    for (const float value : values) {
        text += std::format(",{:.6g}", value);
    }
    return text;
}

}  // namespace

void SeatRecorder::eyeStarted(const GameCamera &game, const GameCamera &eye, bool inCab, double now) {
    if (!opened_) {
        opened_ = true;
        file_.open(modFolder() / "DirtTownVR-seat.csv", std::ios::trunc);
        file_ << "frame,time,cab,camX,camY,camZ,yaw,pitch,roll,near,eyeX,eyeY,eyeZ,order,viewSeen,model0..15,"
                 "joint0_0..15,joint1_0..15\n";
        log::write(file_ ? "seat recorder: writing DirtTownVR-seat.csv" : "seat recorder: the file cannot be written");
    }
    active_ = static_cast<bool>(file_);
    frame_++;
    start_ = std::format("{},{:.4f},{},{:.5f},{:.5f},{:.5f},{:.6f},{:.6f},{:.6f},{:.3f},{:.5f},{:.5f},{:.5f}", frame_,
                         now, inCab ? 1 : 0, game.position[0], game.position[1], game.position[2], game.yaw, game.pitch,
                         game.roll, game.nearM, eye.position[0], eye.position[1], eye.position[2]);
    order_ = 0;
    figures_ = 0;
    last_ = {};
}

void SeatRecorder::eyeEnded() {
    if (active_ && figures_ == 0) {
        write({}, false);  // the camera alone: no figure was drawn
    }
    active_ = false;
}

void SeatRecorder::constants(std::span<const float> data, bool viewSeen) {
    if (!active_) {
        return;
    }
    order_++;
    if (data.size() == kObjectFloats) {
        std::ranges::copy(data, last_.begin());
    } else if (data.size() == kJointFloats && figures_ < kMostFigures) {
        const std::span place = std::span<const float>(last_).subspan(kModelAt + kPlaceAt, 3);
        const bool near =
            std::ranges::all_of(place, [](float value) { return std::abs(static_cast<double>(value)) < kNearM; });
        if (near) {
            figures_++;
            write(data, viewSeen);
        }
    }
}

void SeatRecorder::write(std::span<const float> joints, bool viewSeen) {
    constexpr std::size_t kTwoJoints = 32;
    file_ << start_ << std::format(",{},{}", order_, viewSeen ? 1 : 0);
    if (!joints.empty()) {
        file_ << numbers(std::span<const float>(last_).subspan(kModelAt, 16)) << numbers(joints.first(kTwoJoints));
    }
    file_ << '\n';
}

}  // namespace dtvr::stereo
