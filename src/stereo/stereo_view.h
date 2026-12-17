// stereo_view.h - the game in the headset: has the game's renderer draw the scene once for each eye, and shows both,
// with the interface in front.
// Everything runs on the game's render thread, from the game's own SDL calls (src/mod/sdl_hooks.cpp).
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <d3d12.h>
#include "common/frame_times.h"
#include "common/settings.h"
#include "mod/hotkey.h"
#include "mod/sdl_table.h"
#include "stereo/driver_figure.h"
#include "stereo/eye_camera.h"
#include "stereo/game_camera.h"
#include "stereo/look_around.h"
#include "stereo/look_input.h"
#include "stereo/renderer_finder.h"
#include "stereo/resize_finder.h"
#include "stereo/seat_memory.h"
#include "stereo/seat_view.h"
#include "stereo/steady_camera.h"
#include "stereo/steady_tilt.h"
#include "ui/interface_mirror.h"
#include "xr/headset.h"

namespace dtvr::stereo {

// The game's scene renderer. The last argument is a second command buffer for the post-processing.
using RenderFunction = void (*)(void *renderer, void *commands, void *world, const GameCamera *camera, float time,
                                void *postCommands);

// The game's function that sets the size its scene is drawn at: each side times the scale.
using ResizeFunction = void (*)(void *renderer, std::uint32_t width, std::uint32_t height, float scale);

struct SceneSize {
    std::uint32_t width = 0;
    std::uint32_t height = 0;
    float scale = 1.0f;
};

// The arguments of one call of the renderer.
struct RenderCall {
    void *renderer = nullptr;
    void *commands = nullptr;
    void *world = nullptr;
    const GameCamera *camera = nullptr;
    float time = 0.0f;
    void *postCommands = nullptr;
};

class StereoView {
  public:
    // The interface is shown in the headset with the scene.
    explicit StereoView(ui::InterfaceMirror &mirror) : interface_(mirror) {}

    // False without a headset: nothing else does anything then.
    bool start(SDL_GPUDevice *device, ID3D12CommandQueue *queue, const SdlTable &sdl, const Settings &settings);
    void stop();

    // The player looks around: the mouse has moved, or the game has read the right stick, -1 to 1.
    LookInput &lookInput() {
        return input_;
    }

    // The game asks for its next window image, with the command buffer that will show it.
    void windowRequested(SDL_GPUCommandBuffer *commands);

    // How long the game waited for that image, milliseconds.
    void windowWaited(double time) {
        times_.add(FrameTimes::Part::window, time);
    }

    // The game is about to submit commands.
    void submitting() {
        headset_.workStarts();
    }

    // The game has submitted a command buffer.
    void submitted(SDL_GPUCommandBuffer *commands);

    // The game begins drawing into a texture.
    void passStarted(const SDL_GPUColorTargetInfo *targets, Uint32 count);

    // The game gives shader constants: what to give the shaders instead, valid until the next call.
    std::span<const std::byte> constants(std::span<const std::byte> data);

    // Whether the game's drawing is to be left out now.
    bool leavesOutDrawing() const {
        return asking_ && scenePass_;
    }

    // The game calls its renderer, from this address.
    void render(RenderFunction original, const RenderCall &call, const void *from);

    // The size to draw at instead of the game's: the headset's, for the scene, while it is worn.
    SceneSize sceneSize(const void *renderer, const SceneSize &wanted);

  private:
    const xr::EyeViews *beginFrame();
    void endFrame();
    void handleKeys(const xr::EyeViews &views);
    GameCamera steadyCamera(RenderFunction original, const RenderCall &call);
    std::optional<Pose> seatNow(RenderFunction original, const RenderCall &call);
    bool drawEye(RenderFunction original, const RenderCall &call, const EyeView &view, std::size_t index);
    bool keepImage(SDL_GPUCommandBuffer *commands, std::size_t index);
    bool prepareEyeTextures(const SDL_GPUTextureCreateInfo &like);
    void releaseEyeTextures();
    void followRenderers(void *renderer);
    bool worn() const;
    double nowMs() const;
    void countTime();

    SDL_GPUDevice *device_ = nullptr;
    SdlTable sdl_;
    ui::InterfaceMirror &interface_;
    xr::Headset headset_;
    RendererFinder finder_;
    ResizeFinder resizeFinder_;
    std::optional<TrackingOrigin> origin_;

    Settings settings_;
    Hotkey recenterKey_{VK_F5};
    Hotkey horizonKey_{VK_F6};
    CabView cabView_;
    SeatView seatView_;
    SeatMemory seatMemory_;
    LookInput input_;
    LookAround look_;
    SteadyTilt tilt_;
    DriverFigure driver_;

    FrameTimes times_;

    // This frame.
    const xr::EyeViews *views_ = nullptr;
    bool asked_ = false;            // the headset, for its views
    std::optional<double> wornMs_;  // when it last wanted a picture
    SDL_GPUCommandBuffer *windowCommands_ = nullptr;
    SDL_GPUCommandBuffer *sceneCommands_ = nullptr;  // both eyes are drawn with it

    // The game draws the scene and small previews with several renderers; the scene's has the largest image.
    void *sceneRenderer_ = nullptr;
    void *largestRenderer_ = nullptr;        // so far in this frame
    SDL_GPUTextureCreateInfo sceneImage_{};  // what the scene's drew into
    SDL_GPUTextureCreateInfo largestImage_{};

    // While an eye is drawn.
    Vector3 gameCamera_;  // the place of the game's own camera
    const EyeCamera *eye_ = nullptr;
    SDL_GPUTexture *target_ = nullptr;                // the last image a render call drew into
    std::optional<ViewReplacement> replacement_;      // the game's view of the eye's camera, and the eye's
    std::array<float, kViewBlockFloats> replaced_{};  // constants with the eye's view

    std::array<SDL_GPUTexture *, 2> eyeTextures_{};
    SDL_GPUTextureCreateInfo eyeTextureInfo_{};

    double pictureScale_ = 1.0;     // of the eye being drawn
    double outlineWidth_ = 0.0;     // the last one, in pixels
    std::size_t replacements_ = 0;  // matrices, in the eye being drawn
    bool windowSubmitted_ = false;
    bool sceneSubmitted_ = false;
    bool asking_ = false;       // the game's renderer runs only to tell where the seat is
    bool scenePass_ = false;    // what the game draws now goes into an image of the scene's size
    bool viewIsFixed_ = false;  // to the seat, in the last frame
    bool described_ = false;    // the first stereo frame is in the log
};

}  // namespace dtvr::stereo
