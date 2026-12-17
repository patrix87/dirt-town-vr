// driver_seat.cpp - a hook on the function the game reads its machines' data with.
#include "gamedata/driver_seat.h"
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

// Reads a value of a machine by its name. Signature found by dirttown-vr-mod.
using MachineReader = float (*)(void *table, const char *name, float valueWhenMissing);

constexpr std::string_view kSeatTravel = "seat_travel";  // metres

struct Hooks {
    MachineReader readMachine = nullptr;
    std::atomic<bool> seatLogged{false};  // the game loads machines on several threads
};

Hooks &hooks() {
    static Hooks instance;
    return instance;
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

void holdDriverSeat() {
    if (!replaceReader({kSeatTravel, "seat_hz", "seat_damping"}, &readMachine, hooks().readMachine)) {
        log::write("the game's function that reads its machines was not found; the driver's seat bounces");
    }
}

}  // namespace dtvr::gamedata
