// settings.h - what the player can choose, and the text of the file it is kept in: DirtTownVR.ini beside the mod,
// written by the launcher and by the mod.
#pragma once
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <string_view>
#include "common/text_file.h"

namespace dtvr {

constexpr const char *kSettingsFile = "DirtTownVR.ini";

struct Settings {
    bool levelHorizon = false;  // the view does not lean with the machine or the ground
    bool seatTravel = false;    // the driver's seat bounces, as in the game
    bool mouseLook = true;      // the mouse and the right stick turn the view in a cab
};

namespace settings_text {

constexpr std::string_view kLevelHorizon = "level_horizon";
constexpr std::string_view kSeatTravel = "seat_travel";
constexpr std::string_view kMouseLook = "mouse_look";
constexpr std::string_view kOn = "on";
constexpr std::string_view kOff = "off";

inline std::string_view trimmed(std::string_view text) {
    constexpr std::string_view kBlank = " \t\r";
    const std::size_t begin = text.find_first_not_of(kBlank);
    return begin == std::string_view::npos ? std::string_view()
                                           : text.substr(begin, text.find_last_not_of(kBlank) - begin + 1);
}

inline void readSwitch(std::string_view value, bool &setting) {
    if (value == kOn || value == kOff) {
        setting = value == kOn;
    }
}

}  // namespace settings_text

// Lines of "name = on" or "name = off". What is missing or cannot be read keeps its default.
inline Settings parseSettings(const std::string &text) {
    Settings settings;
    std::istringstream lines(text);
    for (std::string line; std::getline(lines, line);) {
        const std::size_t equals = line.find('=');
        if (equals == std::string::npos) {
            continue;
        }
        const std::string_view name = settings_text::trimmed(std::string_view(line).substr(0, equals));
        const std::string_view value = settings_text::trimmed(std::string_view(line).substr(equals + 1));
        if (name == settings_text::kLevelHorizon) {
            settings_text::readSwitch(value, settings.levelHorizon);
        } else if (name == settings_text::kSeatTravel) {
            settings_text::readSwitch(value, settings.seatTravel);
        } else if (name == settings_text::kMouseLook) {
            settings_text::readSwitch(value, settings.mouseLook);
        }
    }
    return settings;
}

inline std::string formatSettings(const Settings &settings) {
    const auto line = [](std::string_view name, bool value) {
        return std::string(name) + " = " + std::string(value ? settings_text::kOn : settings_text::kOff) + "\n";
    };
    return line(settings_text::kLevelHorizon, settings.levelHorizon) +
           line(settings_text::kSeatTravel, settings.seatTravel) + line(settings_text::kMouseLook, settings.mouseLook);
}

// The defaults when there is no file yet.
inline Settings loadSettings(const std::filesystem::path &file) {
    return parseSettings(readText(file).value_or(std::string()));
}

// Whether the file could be written.
inline bool saveSettings(const std::filesystem::path &file, const Settings &settings) {
    std::ofstream stream(file, std::ios::binary);
    stream << formatSettings(settings);
    stream.close();
    return !stream.fail();
}

}  // namespace dtvr
