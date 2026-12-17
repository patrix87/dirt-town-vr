// fake_game.cpp - a stand-in for Dirt Town: draws with SDL's GPU functions as the game does, with SDL3_DYNAMIC_API
// naming the mod, so the whole mod runs without the game. Its renderer takes a camera and uploads a view block like the
// game's, and paints its picture red or green, after the side of the game's camera it is called for.
// Usage: dtvr_fake_game flat|vr <the mod's log>
//   flat  without an OpenXR runtime: the mod must say so and leave the game alone
//   vr    with the fake headset: each eye must get its own picture
// Exit code 77: no Direct3D 12 here, nothing tested.
#include <algorithm>
#include <array>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iterator>
#include <numbers>
#include <string>
#include <string_view>
#include <windows.h>
#include <SDL3/SDL.h>
#include <imgui.h>
#include <backends/imgui_impl_sdlgpu3.h>
#include "fake_headset/fake_headset.h"
#include "stereo/game_camera.h"

namespace {

using dtvr::stereo::GameCamera;

constexpr int kSkipped = 77;
constexpr int kFrames = 200;      // the mod watches candidates for the game's functions for 90 of them
constexpr int kMenuFrames = 110;  // the main menu, then the map; the fake headset is put on after that
constexpr int kWindowSize = 64;
constexpr double kCameraX = 10.0;
constexpr float kCabNear = 0.05f;  // metres
constexpr ImU32 kSheet = IM_COL32(0, 0, 255, 128);

// Looks along -z, so the eyes are apart along x.
constexpr GameCamera kCamera{.position = {kCameraX, 2.0, 5.0, 0.0},
                             .yaw = 0.0f,
                             .pitch = 0.0f,
                             .fovDegrees = 60.0f,
                             .roll = 0.0f,
                             .nearM = 0.3f,
                             .farM = 2000.0f,
                             .padding = {}};

struct Game {
    SDL_GPUDevice *device = nullptr;
    SDL_Window *window = nullptr;
    SDL_GPUTexture *picture = nullptr;
    Uint32 width = 0;
    Uint32 height = 0;
    int frame = 0;
};

int fail(const char *what) {
    std::printf("fake_game: FAILED %s: %s\n", what, SDL_GetError());
    return 1;
}

// The game's view block: a symmetric view of the camera, then much that does not matter here.
__declspec(noinline) void uploadView(SDL_GPUCommandBuffer *commands, const GameCamera &camera) {
    constexpr std::size_t kViewFloats = 532;
    constexpr std::size_t kInverseAt = 16;
    constexpr std::size_t kViewAt = 48;
    const dtvr::Matrix4 view = dtvr::rotationMatrix(dtvr::inverse(dtvr::aboutUp(-static_cast<double>(camera.yaw)) *
                                                                  dtvr::aboutRight(static_cast<double>(camera.pitch))));
    const dtvr::Matrix4 projection{1.0f, 0.0f, 0.0f, 0.0f,  0.0f, 1.0f, 0.0f, 0.0f,
                                   0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f, 0.5f, 0.0f};
    std::array<float, kViewFloats> block{};
    std::ranges::copy(dtvr::multiply(projection, view), block.begin());
    std::ranges::copy(projection, block.begin() + kInverseAt);
    std::ranges::copy(view, block.begin() + kViewAt);
    SDL_PushGPUVertexUniformData(commands, 0, block.data(), sizeof block);
}

// The game's figure of a driver on the seat, whose head is at the game's camera: an object's matrices, then its joints.
void uploadDriver(SDL_GPUCommandBuffer *commands, const GameCamera &eye) {
    constexpr std::size_t kObjectFloats = 60;
    constexpr std::size_t kJointFloats = 1280;
    constexpr std::size_t kModelAt = 16;
    constexpr double kSeatBelowHead = 1.1;                                        // metres
    dtvr::Matrix4 model = dtvr::rotationMatrix(dtvr::aboutUp(std::numbers::pi));  // it looks along its own z
    const std::array<float, 3> place{static_cast<float>(kCamera.position[0] - eye.position[0]),
                                     static_cast<float>(kCamera.position[1] - kSeatBelowHead - eye.position[1]),
                                     static_cast<float>(kCamera.position[2] - eye.position[2])};
    std::ranges::copy(place, model.end() - 4);
    std::array<float, kObjectFloats> object{};
    std::ranges::copy(model, object.begin() + kModelAt);
    const std::array<float, kJointFloats> joints{};
    SDL_PushGPUVertexUniformData(commands, 0, object.data(), sizeof object);
    SDL_PushGPUVertexUniformData(commands, 1, joints.data(), sizeof joints);
}

// With the arguments of the game's renderer.
// NOLINTNEXTLINE(misc-const-correctness): the signature is the game's
__declspec(noinline) void render(void *renderer, void *commandBuffer, void * /*world*/, const GameCamera *camera,
                                 float /*time*/, void * /*postCommands*/) {
    const auto *game = static_cast<const Game *>(renderer);
    auto *commands = static_cast<SDL_GPUCommandBuffer *>(commandBuffer);
    uploadView(commands, *camera);
    uploadDriver(commands, *camera);
    SDL_GPUColorTargetInfo target{};
    target.texture = game->picture;
    target.load_op = SDL_GPU_LOADOP_CLEAR;
    target.store_op = SDL_GPU_STOREOP_STORE;
    target.clear_color = {camera->position[0] < kCameraX ? 1.0f : 0.0f, camera->position[0] > kCameraX ? 1.0f : 0.0f,
                          0.0f, 1.0f};
    SDL_EndGPURenderPass(SDL_BeginGPURenderPass(commands, &target, 1, nullptr));
}

// With the arguments of the game's function that sets the size of the scene.
__declspec(noinline) void resize(void *renderer, std::uint32_t width, std::uint32_t height, float scale) {
    auto *game = static_cast<Game *>(renderer);
    SDL_GPUTextureCreateInfo info{};
    info.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    info.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
    info.width = static_cast<Uint32>(static_cast<float>(width) * scale);
    info.height = static_cast<Uint32>(static_cast<float>(height) * scale);
    info.layer_count_or_depth = 1;
    info.num_levels = 1;
    if (info.width != game->width || info.height != game->height) {
        SDL_ReleaseGPUTexture(game->device, game->picture);
        game->picture = SDL_CreateGPUTexture(game->device, &info);
        game->width = info.width;
        game->height = info.height;
    }
}

// As in the game: in the main menu each frame the size, then the scene.
__declspec(noinline) void drawMenu(Game &game, SDL_GPUCommandBuffer *commands, float time) {
    const GameCamera camera = kCamera;
    resize(&game, kWindowSize, kWindowSize, 1.0f);
    render(&game, commands, nullptr, &camera, time, nullptr);
    game.frame++;  // last, so the renderer returns here and not to this function's caller
}

// As the game does: with Dear ImGui, onto the image of the window. A half transparent blue sheet.
void drawInterface(SDL_GPUCommandBuffer *commands, SDL_GPUTexture *window) {
    ImGui_ImplSDLGPU3_NewFrame();
    ImGui::NewFrame();
    ImGui::GetBackgroundDrawList()->AddRectFilled({0.0f, 0.0f}, ImGui::GetIO().DisplaySize, kSheet);
    ImGui::Render();
    ImGui_ImplSDLGPU3_PrepareDrawData(ImGui::GetDrawData(), commands);
    SDL_GPUColorTargetInfo target{};
    target.texture = window;
    target.load_op = SDL_GPU_LOADOP_LOAD;
    target.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPURenderPass *pass = SDL_BeginGPURenderPass(commands, &target, 1, nullptr);
    ImGui_ImplSDLGPU3_RenderDrawData(ImGui::GetDrawData(), commands, pass);
    SDL_EndGPURenderPass(pass);
}

// On a map the renderer is called from another place, and the size is not set just before it. The player is in a cab
// and has turned the driver's head aside.
__declspec(noinline) void drawMap(Game &game, SDL_GPUCommandBuffer *commands, float time) {
    GameCamera camera = kCamera;
    camera.nearM = kCabNear;
    camera.yaw = 1.0f;
    render(&game, commands, nullptr, &camera, time, nullptr);
    game.frame++;  // last, so the renderer returns here and not to this function's caller
}

bool drawFrame(Game &game) {
    SDL_GPUCommandBuffer *commands = SDL_AcquireGPUCommandBuffer(game.device);
    SDL_GPUTexture *window = nullptr;
    if (commands == nullptr ||
        !SDL_WaitAndAcquireGPUSwapchainTexture(commands, game.window, &window, nullptr, nullptr)) {
        return false;
    }
    const auto time = static_cast<float>(game.frame);
    if (game.frame < kMenuFrames) {
        drawMenu(game, commands, time);
    } else {
        resize(&game, kWindowSize, kWindowSize, 1.0f);
        drawMap(game, commands, time);
    }
    if (window != nullptr) {
        SDL_GPUBlitInfo blit{};
        blit.source.texture = game.picture;
        blit.source.w = game.width;
        blit.source.h = game.height;
        blit.destination.texture = window;
        blit.destination.w = kWindowSize;
        blit.destination.h = kWindowSize;
        SDL_BlitGPUTexture(commands, &blit);
    }
    if (window != nullptr) {
        drawInterface(commands, window);
    }
    return SDL_SubmitGPUCommandBuffer(commands);
}

bool open(Game &game) {
    game.window = SDL_CreateWindow("fake game", kWindowSize, kWindowSize, SDL_WINDOW_HIDDEN);
    if (game.window == nullptr || !SDL_ClaimWindowForGPUDevice(game.device, game.window)) {
        return false;
    }
    resize(&game, kWindowSize, kWindowSize, 1.0f);
    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().DisplaySize = {kWindowSize, kWindowSize};
    ImGui_ImplSDLGPU3_InitInfo backend;
    backend.Device = game.device;
    backend.ColorTargetFormat = SDL_GetGPUSwapchainTextureFormat(game.device, game.window);
    return ImGui_ImplSDLGPU3_Init(&backend) && game.picture != nullptr;
}

void close(const Game &game) {
    ImGui_ImplSDLGPU3_Shutdown();
    ImGui::DestroyContext();
    SDL_ReleaseGPUTexture(game.device, game.picture);
    SDL_ReleaseWindowFromGPUDevice(game.device, game.window);
    SDL_DestroyWindow(game.window);
    SDL_DestroyGPUDevice(game.device);
    SDL_Quit();
}

// What the fake headset was shown; it is loaded by the mod's OpenXR loader, in this process.
bool eyesAreRight() {
    constexpr std::uint32_t kRed = 0xFF0000FF;  // as bytes: red, green, blue, opaque
    constexpr std::uint32_t kGreen = 0xFF00FF00;
    HMODULE const headset = GetModuleHandleW(L"dtvr_fake_headset.dll");
    const auto pictures =
        reinterpret_cast<decltype(&fakeHeadsetPictures)>(GetProcAddress(headset, "fakeHeadsetPictures"));
    const auto pixel = reinterpret_cast<decltype(&fakeHeadsetPixel)>(GetProcAddress(headset, "fakeHeadsetPixel"));
    if (pictures == nullptr || pixel == nullptr || pictures() == 0) {
        std::puts("fake_game: FAILED: the headset was shown nothing");
        return false;
    }
    std::printf("fake_game: %d pictures, left %08x, right %08x\n", pictures(), pixel(0), pixel(1));
    return pixel(0) == kRed && pixel(1) == kGreen;
}

// The interface hangs ahead as a half transparent panel, and the cursor at the mouse, in front of it.
bool interfaceIsRight() {
    constexpr std::uint32_t kBlue = 0x80800000;  // premultiplied
    HMODULE const headset = GetModuleHandleW(L"dtvr_fake_headset.dll");
    const auto panels = reinterpret_cast<decltype(&fakeHeadsetPanels)>(GetProcAddress(headset, "fakeHeadsetPanels"));
    const auto panel = reinterpret_cast<decltype(&fakeHeadsetPanel)>(GetProcAddress(headset, "fakeHeadsetPanel"));
    if (panels == nullptr || panel == nullptr || panels() == 0) {
        std::puts("fake_game: FAILED: the headset was shown no interface");
        return false;
    }
    FakePanel sheet;
    panel(0, &sheet);
    std::printf("fake_game: %d panels; interface %08x, %g x %g m at %g %g %g\n", panels(), sheet.pixel, sheet.width,
                sheet.height, sheet.x, sheet.y, sheet.z);
    bool right = sheet.pixel == kBlue && sheet.width == sheet.height && sheet.x == 0.0f && sheet.z < -1.0f;
    if (panels() == 2) {  // the real mouse decides where the cursor is, and whether it is over the window
        FakePanel cursor;
        panel(1, &cursor);
        std::printf("fake_game: cursor %g m wide at %g %g %g\n", cursor.width, cursor.x, cursor.y, cursor.z);
        right = right && cursor.width < sheet.width && cursor.z > sheet.z;
    }
    return right;
}

// Like the game's function that reads a machine's data: the mod finds it by these names.
__declspec(noinline) float readMachine(void * /*table*/, const char *name, float valueWhenMissing) {
    return valueWhenMissing + static_cast<float>(std::string_view(name).size());
}

// Whether the mod keeps the driver's seat still, and changes nothing else.
bool seatIsStill() {
    const float rate = readMachine(nullptr, "seat_hz", 1.0f);
    const float damping = readMachine(nullptr, "seat_damping", 1.0f);
    const float travel = readMachine(nullptr, "seat_travel", 1.0f);
    std::printf("fake_game: the seat bounces by %g\n", travel);
    return travel == 0.0f && rate != 0.0f && damping != 0.0f;
}

// Like the game's function that reads the settings of its figures.
__declspec(noinline) void readFigure(void * /*table*/, const char *name, float *value) {
    *value += static_cast<float>(std::string_view(name).size());
}

// Whether the mod keeps the driver's head from turning and leaning, and changes nothing else.
bool headIsStill() {
    std::array<float, 4> values{1.0f, 1.0f, 1.0f, 1.0f};
    readFigure(nullptr, "figure.look_yaw_max_deg", &values[0]);
    readFigure(nullptr, "figure.look_pitch_max_deg", &values[1]);
    readFigure(nullptr, "look_back.from_deg", &values[2]);
    readFigure(nullptr, "figure.gait_half_life_s", &values[3]);
    std::printf("fake_game: the head turns by %g and %g, leans from %g; %g\n", values[0], values[1], values[2],
                values[3]);
    constexpr float kUnchanged = 24.0f;
    constexpr float kFullTurn = 360.0f;
    return values[0] < 1.0f && values[1] < 1.0f && values[2] > kFullTurn && values[3] == kUnchanged;
}

std::string logText(const char *logFile) {
    std::ifstream stream(logFile);
    return {std::istreambuf_iterator<char>(stream), {}};
}

int play(bool headset, const char *logFile) {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        return fail("SDL_Init");
    }
    Game game;
    game.device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_DXIL, false, "direct3d12");
    if (game.device == nullptr) {
        std::printf("fake_game: skipped, no Direct3D 12: %s\n", SDL_GetError());
        return kSkipped;
    }
    if (!open(game)) {
        return fail("window");
    }
    while (game.frame < kFrames) {
        if (!drawFrame(game)) {
            return fail("frame");
        }
    }
    const bool shown = (!headset || (eyesAreRight() && interfaceIsRight())) && seatIsStill() && headIsStill();
    close(game);
    const std::string log = logText(logFile);
    std::printf("%s", log.c_str());
    const auto says = [&log](std::string_view text) {
        return log.find(text) != std::string::npos;
    };
    const bool logged =
        headset ? says("stereo: 100 x 110 pixels per eye") && says("stereo: the view is fixed to the driver's seat")
                : says("headset: not connected; the game stays flat");
    std::puts(shown && logged ? "fake_game: ok" : "fake_game: FAILED");
    return shown && logged ? 0 : 1;
}

}  // namespace

// NOLINTNEXTLINE(misc-const-correctness): the signature of main is fixed
int main(int argc, char **argv) {
    constexpr int kArguments = 3;
    try {
        return argc == kArguments ? play(std::string_view(argv[1]) == "vr", argv[2]) : 1;
    } catch (const std::exception &error) {
        std::printf("fake_game: FAILED %s\n", error.what());
        return 1;
    }
}
