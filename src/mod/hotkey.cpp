// hotkey.cpp - asking Windows for the key, so the game does not have to pass it on.
#include "mod/hotkey.h"
#include <utility>
#include <windows.h>

namespace dtvr {
namespace {

bool gameHasKeyboard() {
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    return process == GetCurrentProcessId();
}

}  // namespace

bool Hotkey::pressed() {
    constexpr unsigned int kDown = 0x8000;
    const bool down = (static_cast<unsigned int>(GetAsyncKeyState(key_)) & kDown) != 0 && gameHasKeyboard();
    return !std::exchange(held_, down) && down;
}

}  // namespace dtvr
