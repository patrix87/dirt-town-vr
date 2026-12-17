// sdl_hooks.cpp - following the game through its SDL calls: the headset starts with the game's graphics device, gets a
// frame with each of the game's frames, and stops before the device goes.
#include "mod/sdl_hooks.h"
#include <memory>
#include <windows.h>
#include <MinHook.h>
#include "common/settings.h"
#include "gamedata/driver_seat.h"
#include "mod/game_gpu.h"
#include "mod/log.h"
#include "mod/module_paths.h"
#include "stereo/stereo_view.h"
#include "ui/interface_hooks.h"
#include "ui/interface_mirror.h"

namespace dtvr {
namespace {

struct HookState {
    int sdlVersion = 0;
    Settings settings;  // as the player left them
    SdlTable realSdl;   // without any hooks
    SdlTable sdl;       // as it was before these hooks

    SDL_GPUDevice *device = nullptr;  // the device the headset runs on; nullptr: flat
    DWORD thread = 0;                 // the one that created it, and draws
    ui::InterfaceMirror interfaceMirror;
    stereo::StereoView view{interfaceMirror};
};

HookState &state() {
    // Never destroyed: when the game ends without destroying its device, the destructor would call OpenXR while
    // Windows unloads the DLLs.
    static HookState *const instance = std::make_unique<HookState>().release();
    return *instance;
}

// The stereo view, for calls that concern it: with a headset, on the render thread. Other threads load and prepare.
stereo::StereoView *activeView() {
    HookState &hooks = state();
    return hooks.device != nullptr && GetCurrentThreadId() == hooks.thread ? &hooks.view : nullptr;
}

void startHeadset(SDL_GPUDevice *device) {
    HookState &hooks = state();
    if (device == nullptr || hooks.device != nullptr) {
        return;
    }
    const auto queue = gameQueue(device, hooks.sdlVersion, hooks.sdl.SDL_GetGPUDeviceDriver(device));
    if (!queue) {
        log::write("the game does not draw with Direct3D 12; it stays flat");
        return;
    }
    if (hooks.view.start(device, queue.Get(), hooks.realSdl, hooks.settings)) {
        hooks.interfaceMirror.start(device, hooks.realSdl);
        hooks.thread = GetCurrentThreadId();
        hooks.device = device;
    }
}

// Whether the mouse turns the view: not while the game shows a cursor, and not while a button is held, as it works a
// control then.
bool isLook(const SdlTable &sdl, const SDL_MouseMotionEvent &motion) {
    return motion.state == 0 &&
           (!sdl.SDL_CursorVisible() || sdl.SDL_GetWindowRelativeMouseMode(sdl.SDL_GetWindowFromID(motion.windowID)));
}

bool SDLCALL pollEvent(SDL_Event *event) {
    const bool got = state().sdl.SDL_PollEvent(event);
    if (got && event != nullptr && event->type == SDL_EVENT_MOUSE_MOTION) {
        if (stereo::StereoView *view = activeView(); view != nullptr && isLook(state().realSdl, event->motion)) {
            view->lookInput().mouseMoved();
        }
    }
    return got;
}

Sint16 SDLCALL getGamepadAxis(SDL_Gamepad *gamepad, SDL_GamepadAxis axis) {
    const Sint16 value = state().sdl.SDL_GetGamepadAxis(gamepad, axis);
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        const double share = static_cast<double>(value) / SDL_JOYSTICK_AXIS_MAX;
        if (axis == SDL_GAMEPAD_AXIS_RIGHTX) {
            view->lookInput().stickRight(share);
        } else if (axis == SDL_GAMEPAD_AXIS_RIGHTY) {
            view->lookInput().stickDown(share);
        }
    }
    return value;
}

bool SDLCALL getGamepadButton(SDL_Gamepad *gamepad, SDL_GamepadButton button) {
    const bool down = state().sdl.SDL_GetGamepadButton(gamepad, button);
    const bool dpad = button == SDL_GAMEPAD_BUTTON_DPAD_UP || button == SDL_GAMEPAD_BUTTON_DPAD_DOWN ||
                      button == SDL_GAMEPAD_BUTTON_DPAD_LEFT || button == SDL_GAMEPAD_BUTTON_DPAD_RIGHT;
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        if (dpad) {
            view->lookInput().button(down);
        } else if (button == SDL_GAMEPAD_BUTTON_LEFT_STICK) {
            view->lookInput().leftStickIn(down);
        }
    }
    return down;
}

SDL_GPUDevice *SDLCALL createDevice(SDL_GPUShaderFormat formats, bool debug, const char *name) {
    SDL_GPUDevice *device = state().sdl.SDL_CreateGPUDevice(formats, debug, name);
    startHeadset(device);
    return device;
}

SDL_GPUDevice *SDLCALL createDeviceWithProperties(SDL_PropertiesID properties) {
    SDL_GPUDevice *device = state().sdl.SDL_CreateGPUDeviceWithProperties(properties);
    startHeadset(device);
    return device;
}

void SDLCALL destroyDevice(SDL_GPUDevice *device) {
    HookState &hooks = state();
    if (device != nullptr && device == hooks.device) {
        hooks.view.stop();
        hooks.interfaceMirror.stop();
        hooks.device = nullptr;
    }
    hooks.sdl.SDL_DestroyGPUDevice(device);
}

bool SDLCALL acquireSwapchain(SDL_GPUCommandBuffer *commands, SDL_Window *window, SDL_GPUTexture **texture,
                              Uint32 *width, Uint32 *height) {
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        view->windowRequested(commands);
    }
    return state().sdl.SDL_AcquireGPUSwapchainTexture(commands, window, texture, width, height);
}

bool SDLCALL waitAndAcquireSwapchain(SDL_GPUCommandBuffer *commands, SDL_Window *window, SDL_GPUTexture **texture,
                                     Uint32 *width, Uint32 *height) {
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        view->windowRequested(commands);
    }
    return state().sdl.SDL_WaitAndAcquireGPUSwapchainTexture(commands, window, texture, width, height);
}

bool SDLCALL submit(SDL_GPUCommandBuffer *commands) {
    const bool result = state().sdl.SDL_SubmitGPUCommandBuffer(commands);
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        view->submitted(commands);
    }
    return result;
}

SDL_GPUFence *SDLCALL submitWithFence(SDL_GPUCommandBuffer *commands) {
    SDL_GPUFence *fence = state().sdl.SDL_SubmitGPUCommandBufferAndAcquireFence(commands);
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        view->submitted(commands);
    }
    return fence;
}

SDL_GPURenderPass *SDLCALL beginRenderPass(SDL_GPUCommandBuffer *commands, const SDL_GPUColorTargetInfo *targets,
                                           Uint32 count, const SDL_GPUDepthStencilTargetInfo *depth) {
    if (stereo::StereoView *view = activeView(); view != nullptr) {
        view->passStarted(targets, count);
    }
    return state().sdl.SDL_BeginGPURenderPass(commands, targets, count, depth);
}

// Whether to leave out what the game draws now: it is only asked where the seat is.
bool leavesOut() {
    const stereo::StereoView *view = activeView();
    return view != nullptr && view->leavesOutDrawing();
}

void SDLCALL draw(SDL_GPURenderPass *pass, Uint32 vertices, Uint32 instances, Uint32 firstVertex,
                  Uint32 firstInstance) {
    if (!leavesOut()) {
        state().sdl.SDL_DrawGPUPrimitives(pass, vertices, instances, firstVertex, firstInstance);
    }
}

void SDLCALL drawIndexed(SDL_GPURenderPass *pass, Uint32 indices, Uint32 instances, Uint32 firstIndex,
                         Sint32 vertexOffset, Uint32 firstInstance) {
    if (!leavesOut()) {
        state().sdl.SDL_DrawGPUIndexedPrimitives(pass, indices, instances, firstIndex, vertexOffset, firstInstance);
    }
}

void SDLCALL drawIndirect(SDL_GPURenderPass *pass, SDL_GPUBuffer *buffer, Uint32 offset, Uint32 count) {
    if (!leavesOut()) {
        state().sdl.SDL_DrawGPUPrimitivesIndirect(pass, buffer, offset, count);
    }
}

void SDLCALL drawIndexedIndirect(SDL_GPURenderPass *pass, SDL_GPUBuffer *buffer, Uint32 offset, Uint32 count) {
    if (!leavesOut()) {
        state().sdl.SDL_DrawGPUIndexedPrimitivesIndirect(pass, buffer, offset, count);
    }
}

std::span<const std::byte> shaderConstants(const void *data, Uint32 length) {
    const std::span given(static_cast<const std::byte *>(data), length);
    stereo::StereoView *view = data != nullptr ? activeView() : nullptr;
    return view != nullptr ? view->constants(given) : given;
}

void SDLCALL pushVertexData(SDL_GPUCommandBuffer *commands, Uint32 slot, const void *data, Uint32 length) {
    state().sdl.SDL_PushGPUVertexUniformData(commands, slot, shaderConstants(data, length).data(), length);
}

void SDLCALL pushFragmentData(SDL_GPUCommandBuffer *commands, Uint32 slot, const void *data, Uint32 length) {
    state().sdl.SDL_PushGPUFragmentUniformData(commands, slot, shaderConstants(data, length).data(), length);
}

void SDLCALL pushComputeData(SDL_GPUCommandBuffer *commands, Uint32 slot, const void *data, Uint32 length) {
    state().sdl.SDL_PushGPUComputeUniformData(commands, slot, shaderConstants(data, length).data(), length);
}

}  // namespace

void installSdlHooks(SdlTable &game, int sdlVersion) {
    const MH_STATUS status = MH_Initialize();
    if (status != MH_OK) {
        log::info("no hooks on the game ({}); it stays flat", MH_StatusToString(status));
        return;
    }
    HookState &hooks = state();
    hooks.settings = loadSettings(modFolder() / kSettingsFile);
    log::info("settings: level horizon {}, the driver's seat bounces {}", hooks.settings.levelHorizon ? "on" : "off",
              hooks.settings.seatTravel ? "on" : "off");
    if (!hooks.settings.seatTravel) {
        gamedata::holdDriverSeat();
    }
    hooks.sdlVersion = sdlVersion;
    hooks.realSdl = game;
    ui::installInterfaceHooks(game, hooks.interfaceMirror);
    hooks.sdl = game;
    game.SDL_PollEvent = &pollEvent;
    game.SDL_GetGamepadAxis = &getGamepadAxis;
    game.SDL_GetGamepadButton = &getGamepadButton;
    game.SDL_CreateGPUDevice = &createDevice;
    game.SDL_CreateGPUDeviceWithProperties = &createDeviceWithProperties;
    game.SDL_DestroyGPUDevice = &destroyDevice;
    game.SDL_AcquireGPUSwapchainTexture = &acquireSwapchain;
    game.SDL_WaitAndAcquireGPUSwapchainTexture = &waitAndAcquireSwapchain;
    game.SDL_SubmitGPUCommandBuffer = &submit;
    game.SDL_SubmitGPUCommandBufferAndAcquireFence = &submitWithFence;
    game.SDL_BeginGPURenderPass = &beginRenderPass;
    game.SDL_DrawGPUPrimitives = &draw;
    game.SDL_DrawGPUIndexedPrimitives = &drawIndexed;
    game.SDL_DrawGPUPrimitivesIndirect = &drawIndirect;
    game.SDL_DrawGPUIndexedPrimitivesIndirect = &drawIndexedIndirect;
    game.SDL_PushGPUVertexUniformData = &pushVertexData;
    game.SDL_PushGPUFragmentUniformData = &pushFragmentData;
    game.SDL_PushGPUComputeUniformData = &pushComputeData;
}

}  // namespace dtvr
