// common_test.cpp - the pure helpers of src/common: log lines and SDL version numbers.
#include "test.h"
#include "common/frame_times.h"
#include "common/settings.h"
#include "common/log_line.h"
#include "common/sdl_version.h"

TEST(log_line_has_aligned_seconds) {
    constexpr double kAnHourIn = 3723.4567;
    CHECK(dtvr::logLine(0.0, "loaded") == "[    0.000] loaded");
    CHECK(dtvr::logLine(kAnHourIn, "an hour in") == "[ 3723.457] an hour in");
}

TEST(sdl_version_from_packed_number) {
    CHECK(dtvr::sdlVersionText(3004022) == "3.4.22");
    CHECK(dtvr::sdlVersionText(3010000) == "3.10.0");
}

TEST(settings_survive_their_file) {
    const dtvr::Settings changed{.levelHorizon = true, .seatTravel = true, .mouseLook = false};
    const dtvr::Settings read = dtvr::parseSettings(dtvr::formatSettings(changed));
    CHECK(read.levelHorizon && read.seatTravel && !read.mouseLook);
}

TEST(damaged_settings_keep_their_defaults) {
    const dtvr::Settings read =
        dtvr::parseSettings("level_horizon = maybe\nno equals sign\n = on\nother = on\r\n\tseat_travel=on \r\n");
    CHECK(!read.levelHorizon);
    CHECK(read.seatTravel);
    CHECK(read.mouseLook);  // not in the file
}

TEST(frame_times_tell_where_the_time_goes) {
    constexpr double kPeriod = 10.0;  // milliseconds
    constexpr int kFrames = 1000;
    constexpr double kWaiting = 3.0;
    constexpr double kUsual = 5.95;
    constexpr double kSlow = 8.95;
    constexpr int kSlowEvery = 10;  // frames
    dtvr::FrameTimes times;
    std::string line;
    for (int i = 0; i <= kFrames; i++) {
        times.add(dtvr::FrameTimes::Part::headset, kWaiting);
        times.add(dtvr::FrameTimes::Part::drawing, 2.0);
        times.addGraphics(i % kSlowEvery == 0 ? kSlow : kUsual);
        if (const auto report = times.endFrame(i * kPeriod, kPeriod)) {
            line = *report;
        }
    }
    const auto says = [&line](std::string_view text) {
        return line.find(text) != std::string::npos;
    };
    CHECK(says("100 frames per second, the headset wants 100."));
    CHECK(says("Graphics card 6.3 ms, 9.0 in the slow ones."));
    CHECK(says("Processor 7.0 ms"));
    CHECK(says("2.0 drawing, 0.0 asking for the seat, 5.0 the game's own."));
    CHECK(says("Waiting for the headset 3.0 ms"));
}
