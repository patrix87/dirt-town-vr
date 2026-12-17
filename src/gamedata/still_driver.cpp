// still_driver.cpp - hooks on the two functions the game reads the driver's and its machines' settings with.
#include "gamedata/still_driver.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <initializer_list>
#include <span>
#include <string_view>
#include <windows.h>
#include <MinHook.h>
#include "gamedata/named_reader.h"
#include "mod/log.h"

namespace dtvr::gamedata {
namespace {

// Each reads a value by its name. Signatures found by dirttown-vr-mod.
using FigureReader = void (*)(void *table, const char *name, float *value);
using MachineReader = float (*)(void *table, const char *name, float valueWhenMissing);

struct Change {
    std::string_view name;
    float value = 0.0f;
};

// The head turns with the view up to an angle, around the neck, and from another angle on the driver leans to look
// back. Together they moved the camera by up to 24 cm. None is 0, as the game may divide by it.
constexpr float kHardly = 0.01f;  // degrees
constexpr float kNever = 720.0f;  // degrees; no view turns as far
constexpr std::array kHeadChanges{
    Change{.name = "figure.look_yaw_max_deg", .value = kHardly},
    Change{.name = "figure.look_pitch_max_deg", .value = kHardly},
    Change{.name = "look_back.from_deg", .value = kNever},
    Change{.name = "look_back.full_deg", .value = kNever + 1.0f},
    Change{.name = "look_back.up_from_deg", .value = kNever},
    Change{.name = "look_back.up_full_deg", .value = kNever + 1.0f},
};
constexpr std::string_view kSeatTravel = "seat_travel";  // metres

struct Hooks {
    FigureReader readFigure = nullptr;
    MachineReader readMachine = nullptr;
    std::atomic<bool> seatLogged{false};  // the game loads machines on several threads
};

Hooks &hooks() {
    static Hooks instance;
    return instance;
}

void readFigure(void *table, const char *name, float *value) {
    const FigureReader original = hooks().readFigure;
    if (original == nullptr) {
        return;  // cannot be: it is set before the hook is on
    }
    original(table, name, value);
    if (name == nullptr || value == nullptr) {
        return;
    }
    const auto change = std::ranges::find(kHeadChanges, std::string_view(name), &Change::name);
    if (change != kHeadChanges.end()) {
        log::info("the driver's head stays still: {} is {} instead of {}", change->name, change->value, *value);
        *value = change->value;
    }
}

float readMachine(void *table, const char *name, float valueWhenMissing) {
    const MachineReader original = hooks().readMachine;
    if (original == nullptr) {
        return valueWhenMissing;  // cannot be: it is set before the hook is on
    }
    const float value = original(table, name, valueWhenMissing);
    if (name == nullptr || name != kSeatTravel) {
        return value;
    }
    if (!hooks().seatLogged.exchange(true)) {
        log::info("the driver's seat stays still; the game bounces it by {} m", value);
    }
    return 0.0f;
}

// The game's program as Windows has loaded it.
Program gameProgram() {
    const auto *image = reinterpret_cast<const std::byte *>(GetModuleHandleW(nullptr));
    const auto *dos = reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const auto *headers = reinterpret_cast<const IMAGE_NT_HEADERS64 *>(image + dos->e_lfanew);
    Program program{.bytes = {image, headers->OptionalHeader.SizeOfImage}, .sections = {}};
    for (const IMAGE_SECTION_HEADER &section :
         std::span(IMAGE_FIRST_SECTION(headers), headers->FileHeader.NumberOfSections)) {
        program.sections.push_back({.begin = section.VirtualAddress,
                                    .size = section.Misc.VirtualSize,
                                    .code = (section.Characteristics & IMAGE_SCN_MEM_EXECUTE) != 0});
    }
    return program;
}

// Puts a function in the place of the one the game reads these settings with. False when that is not possible.
template <class Reader>
bool replaceReader(std::initializer_list<std::string_view> names, Reader with, Reader &original) {
    const Program program = gameProgram();
    const std::optional<std::size_t> place = findReader(program, names);
    if (!place) {
        return false;
    }
    auto *function = const_cast<std::byte *>(&program.bytes[*place]);
    void *trampoline = nullptr;
    if (MH_CreateHook(function, reinterpret_cast<void *>(with), &trampoline) != MH_OK) {
        return false;
    }
    original = reinterpret_cast<Reader>(trampoline);
    return MH_EnableHook(function) == MH_OK;
}

}  // namespace

void holdDriverHead() {
    if (!replaceReader({kHeadChanges[0].name, kHeadChanges[1].name, kHeadChanges[2].name}, &readFigure,
                       hooks().readFigure)) {
        log::write("the game's function that reads the driver's settings was not found; the mouse moves the head");
    }
}

void holdDriverSeat() {
    if (!replaceReader({kSeatTravel, "seat_hz", "seat_damping"}, &readMachine, hooks().readMachine)) {
        log::write("the game's function that reads its machines was not found; the driver's seat bounces");
    }
}

}  // namespace dtvr::gamedata
