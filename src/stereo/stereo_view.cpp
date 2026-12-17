// stereo_view.cpp - one frame in the headset: where the eyes are, the game's renderer once for each, and both pictures
// and the interface to the headset once the game has sent its commands to the graphics card.
#include "stereo/stereo_view.h"
#include <algorithm>
#include <string>
#include "mod/game_gpu.h"
#include "mod/log.h"
#include "mod/module_paths.h"
#include "stereo/render_hook.h"

namespace dtvr::stereo {
namespace {

Uint64 area(const SDL_GPUTextureCreateInfo &info) {
    return static_cast<Uint64>(info.width) * info.height;
}

}  // namespace

bool StereoView::start(SDL_GPUDevice *device, ID3D12CommandQueue *queue, const SdlTable &sdl,
                       const Settings &settings) {
    settings_ = settings;
    device_ = device;
    sdl_ = sdl;
    return headset_.start(queue);
}

void StereoView::stop() {
    headset_.stop();
    releaseEyeTextures();
}

void StereoView::windowRequested(SDL_GPUCommandBuffer *commands) {
    if (void *renderer = finder_.frameEnded(); renderer != nullptr) {
        hookRenderer(renderer, *this);
    }
    if (void *resize = resizeFinder_.frameEnded(); resize != nullptr) {
        hookResize(resize);
    }
    if (windowCommands_ != nullptr) {
        endFrame();  // the last one never reached the graphics card
    }
    if (largestRenderer_ != nullptr) {
        sceneRenderer_ = largestRenderer_;
        sceneImage_ = largestImage_;
        largestRenderer_ = nullptr;
        largestImage_ = {};
    }
    interface_.beginFrame(beginFrame() != nullptr);
    windowCommands_ = commands;
}

// The game may ask for its window image before or after it draws the scene: whichever comes first begins the frame.
const xr::EyeViews *StereoView::beginFrame() {
    if (!asked_) {
        asked_ = true;  // once, also when the headset wants no picture: it makes the game wait each time
        const double before = nowMs();
        views_ = headset_.beginFrame();
        times_.add(FrameTimes::Part::headset, nowMs() - before);
        if (views_ != nullptr) {
            wornMs_ = nowMs();
            handleKeys(*views_);
        }
    }
    return views_;
}

void StereoView::handleKeys(const xr::EyeViews &views) {
    // On foot and outside a machine the left stick's button does something else.
    const bool looksAhead = input_.looksAhead() && viewIsFixed_;
    if (recenterKey_.pressed() || looksAhead || !origin_) {
        origin_ = originAt(views[0], views[1]);
        look_.center();
        log::write("stereo: recentered");
    }
    if (horizonKey_.pressed()) {
        settings_.levelHorizon = !settings_.levelHorizon;
        log::write(settings_.levelHorizon ? "stereo: level horizon" : "stereo: the view leans with the cab");
        if (!saveSettings(modFolder() / kSettingsFile, settings_)) {
            log::write("stereo: the settings could not be saved");
        }
    }
}

void StereoView::submitted(SDL_GPUCommandBuffer *commands) {
    windowSubmitted_ = windowSubmitted_ || (commands != nullptr && commands == windowCommands_);
    sceneSubmitted_ = sceneSubmitted_ || (commands != nullptr && commands == sceneCommands_);
    if (windowSubmitted_ && (sceneCommands_ == nullptr || sceneSubmitted_)) {
        endFrame();
    }
}

void StereoView::endFrame() {
    const double before = nowMs();
    const auto panels = origin_ ? interface_.panels(*origin_) : std::span<const xr::PanelImage>();
    if (sceneSubmitted_) {
        const xr::EyeImages images{textureResource(eyeTextures_[0]), textureResource(eyeTextures_[1])};
        headset_.endFrame(&images, panels);
    } else {
        headset_.endFrame(nullptr, panels);
    }
    times_.add(FrameTimes::Part::headset, nowMs() - before);
    countTime();
    asked_ = false;
    views_ = nullptr;
    windowCommands_ = nullptr;
    sceneCommands_ = nullptr;
    windowSubmitted_ = false;
    sceneSubmitted_ = false;
}

// Whether the headset shows the game. It can miss a picture for a moment, and a change of the scene's size takes time.
bool StereoView::worn() const {
    constexpr double kLastingMs = 1000.0;
    return headset_.running() && wornMs_ && nowMs() - *wornMs_ < kLastingMs;
}

double StereoView::nowMs() const {
    constexpr double kMsPerNs = 1e-6;
    return static_cast<double>(sdl_.SDL_GetTicksNS()) * kMsPerNs;
}

void StereoView::countTime() {
    while (const std::optional<double> time = headset_.graphicsMs()) {
        times_.addGraphics(*time);
    }
    if (const std::optional<std::string> line = times_.endFrame(nowMs(), headset_.periodMs())) {
        log::write(*line);
    }
}

void StereoView::passStarted(const SDL_GPUColorTargetInfo *targets, Uint32 count) {
    scenePass_ = false;
    if (targets == nullptr || count == 0 || targets->texture == nullptr) {
        return;
    }
    const SDL_GPUTextureCreateInfo &info = textureInfo(targets->texture);
    scenePass_ = info.width == sceneImage_.width && info.height == sceneImage_.height;
    if (isPicture(info)) {
        target_ = targets->texture;
    }
    if (eye_ != nullptr && !described_) {
        log::info("stereo: the game draws into {} x {}, format {}", info.width, info.height,
                  static_cast<int>(info.format));
    }
}

std::span<const std::byte> StereoView::constants(std::span<const std::byte> data) {
    const std::span floats(reinterpret_cast<const float *>(data.data()), data.size() / sizeof(float));
    const std::optional<ViewMatrices> view = readViewBlock(floats);
    if (view && headset_.running()) {
        finder_.viewUploaded();
    }
    if (asking_ || eye_ != nullptr) {
        driver_.constants(floats);
    }
    if (eye_ == nullptr) {
        return data;
    }
    if (view && !replacement_ && isViewOf(*view, eye_->camera)) {
        replacement_.emplace(*view, eyeMatrices(*eye_, depthRange(*view)));
    }
    if (!replacement_ || floats.size_bytes() != data.size() || floats.size() > replaced_.size()) {
        return data;
    }
    const std::span copy = std::span(replaced_).first(floats.size());
    std::ranges::copy(floats, copy.begin());
    const std::size_t replaced = replacement_->apply(copy);
    if (view && replaced != 0) {
        outlineWidth_ = outlineWidth(static_cast<double>(copy[kOutlineWidthAt]), pictureScale_);
        copy[kOutlineWidthAt] = static_cast<float>(outlineWidth_);
    }
    replacements_ += replaced;
    return replaced == 0 ? data : std::as_bytes(copy);
}

SceneSize StereoView::sceneSize(const void *renderer, const SceneSize &wanted) {
    if (renderer != sceneRenderer_ || !worn()) {
        return wanted;
    }
    const xr::ImageSize eye = headset_.eyeSize();
    return {.width = eye.width, .height = eye.height, .scale = 1.0f};
}

void StereoView::render(RenderFunction original, const RenderCall &call, const void *from) {
    target_ = nullptr;
    const bool scene = call.renderer == sceneRenderer_ && sceneCommands_ == nullptr;
    if (scene) {
        // Also while the headset is off: the game draws its main menu and its maps from different places, and the
        // function is called just before the renderer in the menu, which comes first.
        resizeFinder_.rendererCalled(from, call.renderer, static_cast<double>(sceneImage_.width) / sceneImage_.height);
    }
    const xr::EyeViews *views = scene ? beginFrame() : nullptr;
    if (views == nullptr) {
        original(call.renderer, call.commands, call.world, call.camera, call.time, call.postCommands);
        followRenderers(call.renderer);
        return;
    }
    const GameCamera camera = steadyCamera(original, call);
    RenderCall steady = call;
    steady.camera = &camera;
    const double before = nowMs();
    // The left eye last: the game then shows it in its window.
    const bool right = drawEye(original, steady, (*views)[1], 1);
    if (viewIsFixed_ && driver_.driver()) {
        seatMemory_.check(*driver_.driver());
    }
    const bool left = drawEye(original, steady, (*views)[0], 0);
    times_.add(FrameTimes::Part::drawing, nowMs() - before);
    followRenderers(call.renderer);
    if (right && left) {
        sceneCommands_ = static_cast<SDL_GPUCommandBuffer *>(call.commands);
        described_ = true;
    }
}

// What stands for the player's head in this frame.
GameCamera StereoView::steadyCamera(RenderFunction original, const RenderCall &call) {
    const double now = static_cast<double>(sdl_.SDL_GetTicksNS()) / SDL_NS_PER_SECOND;
    const bool inCab = cabView_.update(*call.camera, now);
    if (!inCab) {
        seatMemory_.leave();
    }
    gameCamera_ = placeOf(*call.camera);
    const GameCamera camera =
        seatView_.camera(*call.camera, inCab ? seatNow(original, call) : std::optional<Pose>(), now);
    if (seatView_.isFixed() != viewIsFixed_) {
        viewIsFixed_ = seatView_.isFixed();
        look_.leave();
        input_.restart();
        log::write(viewIsFixed_ ? "stereo: the view is fixed to the driver's seat"
                                : "stereo: the view follows the game's camera");
    }
    const bool *keys = sdl_.SDL_GetKeyboardState(nullptr);
    input_.sideButton(keys[SDL_SCANCODE_LEFT] || keys[SDL_SCANCODE_RIGHT]);
    input_.upDownButton(keys[SDL_SCANCODE_UP] || keys[SDL_SCANCODE_DOWN]);
    if (inCab) {
        tilt_.leave();
    }
    const GameCamera steady = inCab ? camera : tilt_.update(camera, input_, now);
    const GameCamera level = settings_.levelHorizon ? withLevelHorizon(steady, viewIsFixed_) : steady;
    if (!viewIsFixed_ || !settings_.mouseLook) {
        return level;
    }
    const bool stickLooked = input_.stickLooks();
    look_.update(*call.camera, camera, input_, now);
    if (input_.stickLooks() != stickLooked) {
        log::write(stickLooked ? "stereo: the right stick works the machine" : "stereo: the right stick looks around");
    }
    return look_.turned(level);
}

// Where the driver's seat is in this frame. The game tells it only while it draws, when the view is settled already. So
// its renderer runs once before, looking straight down at the driver from the game's own camera, which leaves out most
// of the world; and what it draws into the scene's images is dropped, as both eyes draw over them. That is only until
// the mod has found where the game keeps the seat.
std::optional<Pose> StereoView::seatNow(RenderFunction original, const RenderCall &call) {
    if (std::optional<Pose> seat = seatMemory_.read(gameCamera_); seat) {
        return seat;
    }
    if (!isCabCamera(*call.camera) && !viewIsFixed_) {
        return std::nullopt;  // the cab was left a moment ago
    }
    constexpr float kDown = -1.5f;        // radians
    constexpr float kFovDegrees = 60.0f;  // the driver's legs and the seat are in it
    GameCamera down = *call.camera;
    down.pitch = kDown;
    down.roll = 0.0f;
    down.fovDegrees = kFovDegrees;
    driver_.started(gameCamera_, gameCamera_);
    const double before = nowMs();
    asking_ = true;
    original(call.renderer, call.commands, call.world, &down, call.time, call.commands);
    asking_ = false;
    times_.add(FrameTimes::Part::seat, nowMs() - before);
    if (driver_.driver()) {
        seatMemory_.learn(*driver_.driver());
    }
    return driver_.driver();
}

// One call of the game's renderer, with the eye's camera, and its picture kept. The post-processing goes into the same
// commands as the scene: in others, it would run after both eyes, on the last one's picture.
bool StereoView::drawEye(RenderFunction original, const RenderCall &call, const EyeView &view, std::size_t index) {
    if (!origin_) {
        return false;
    }
    const double aspect = static_cast<double>(sceneImage_.width) / std::max(sceneImage_.height, 1U);
    const EyeCamera eye = eyeCamera(*call.camera, *origin_, view, aspect);
    driver_.started(placeOf(eye.camera), gameCamera_);
    target_ = nullptr;
    replacement_.reset();
    pictureScale_ = pictureScale(*call.camera, view);
    replacements_ = 0;
    eye_ = &eye;
    original(call.renderer, call.commands, call.world, &eye.camera, call.time, call.commands);
    eye_ = nullptr;
    if (!described_) {
        log::info("stereo: eye {}: {} matrices replaced, outlines {:.1f} pixels wide", index, replacements_,
                  outlineWidth_);
    }
    return keepImage(static_cast<SDL_GPUCommandBuffer *>(call.commands), index);
}

bool StereoView::keepImage(SDL_GPUCommandBuffer *commands, std::size_t index) {
    if (target_ == nullptr || !prepareEyeTextures(textureInfo(target_))) {
        return false;
    }
    SDL_GPUCopyPass *pass = sdl_.SDL_BeginGPUCopyPass(commands);
    const SDL_GPUTextureLocation from{.texture = target_, .mip_level = 0, .layer = 0, .x = 0, .y = 0, .z = 0};
    const SDL_GPUTextureLocation into{
        .texture = eyeTextures_.at(index), .mip_level = 0, .layer = 0, .x = 0, .y = 0, .z = 0};
    sdl_.SDL_CopyGPUTextureToTexture(pass, &from, &into, eyeTextureInfo_.width, eyeTextureInfo_.height, 1, false);
    sdl_.SDL_EndGPUCopyPass(pass);
    return true;
}

bool StereoView::prepareEyeTextures(const SDL_GPUTextureCreateInfo &like) {
    if (eyeTextures_[0] != nullptr && like.width == eyeTextureInfo_.width && like.height == eyeTextureInfo_.height &&
        like.format == eyeTextureInfo_.format) {
        return true;
    }
    releaseEyeTextures();
    eyeTextureInfo_ = {};
    eyeTextureInfo_.type = SDL_GPU_TEXTURETYPE_2D;
    eyeTextureInfo_.format = like.format;
    // To be sampled: SDL then leaves it in the ALL_SHADER_RESOURCE state the headset expects.
    eyeTextureInfo_.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    eyeTextureInfo_.width = like.width;
    eyeTextureInfo_.height = like.height;
    eyeTextureInfo_.layer_count_or_depth = 1;
    eyeTextureInfo_.num_levels = 1;
    for (SDL_GPUTexture *&texture : eyeTextures_) {
        texture = sdl_.SDL_CreateGPUTexture(device_, &eyeTextureInfo_);
    }
    if (eyeTextures_[0] == nullptr || eyeTextures_[1] == nullptr) {
        log::info("stereo: no textures of {} x {} for the eyes", like.width, like.height);
        releaseEyeTextures();
        return false;
    }
    log::info("stereo: {} x {} pixels per eye", like.width, like.height);
    return true;
}

void StereoView::releaseEyeTextures() {
    for (SDL_GPUTexture *&texture : eyeTextures_) {
        if (texture != nullptr) {
            sdl_.SDL_ReleaseGPUTexture(device_, texture);
            texture = nullptr;
        }
    }
}

void StereoView::followRenderers(void *renderer) {
    if (target_ != nullptr && area(textureInfo(target_)) > area(largestImage_)) {
        largestRenderer_ = renderer;
        largestImage_ = textureInfo(target_);
    }
}

}  // namespace dtvr::stereo
