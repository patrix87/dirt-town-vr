// windows_system.h - what Windows knows about itself, the graphics cards and the VR software.
#pragma once
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace dtvr::launcher {

// The manifest of the active OpenXR runtime, found where the mod's OpenXR loader looks for it. The file may be gone.
std::optional<std::filesystem::path> activeRuntimeManifest();

// The manifests of the OpenXR layers that every VR game gets, with "(off)" behind those that are switched off.
std::vector<std::string> vrLayers();

// Such as "24H2, build 26100".
std::string windowsVersion();

std::vector<std::string> graphicsCards();

// The player's own folder, such as C:\Users\<name>; empty when Windows does not say.
std::filesystem::path personalFolder();

}  // namespace dtvr::launcher
