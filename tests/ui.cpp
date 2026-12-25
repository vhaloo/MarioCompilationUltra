#include "app.h"
#include <memory>
#include <iostream>
#include <cstring>
#include <imgui_internal.h>
using namespace mcu;
namespace mcu { void testSoftwarePrompt(const fs::path &); }
static int checks = 0;
static void check(bool b, const char *m) {
    ++checks;
    if (!b)
        throw std::runtime_error(m);
    std::cout << checks << ": " << m << '\n' << std::flush;
}
int main() {
    try {
        SDL_SetMainReady();
        SDL_SetHint(SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES_EXCEPT, "0x1209/0xa071");
#ifdef _WIN32
        // Windows can expose an XInput pad without a USB VID/PID for the allowlist.
        SDL_SetHint(SDL_HINT_XINPUT_ENABLED, "0");
        SDL_SetHint(SDL_HINT_DIRECTINPUT_ENABLED, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_WGI, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_RAWINPUT, "0");
        SDL_SetHint(SDL_HINT_JOYSTICK_HIDAPI, "0");
#endif
        SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER);
        SDL_VirtualJoystickDesc controller{};
        controller.version = SDL_VIRTUAL_JOYSTICK_DESC_VERSION;
        controller.type = SDL_JOYSTICK_TYPE_GAMECONTROLLER;
        controller.naxes = SDL_CONTROLLER_AXIS_MAX;
        controller.nbuttons = SDL_CONTROLLER_BUTTON_MAX;
        controller.vendor_id = 0x1209;
        controller.product_id = 0xa071;
        controller.name = "MCU controller fixture";
        controller.button_mask = (1u << SDL_CONTROLLER_BUTTON_MAX) - 1;
        controller.axis_mask = (1u << SDL_CONTROLLER_AXIS_MAX) - 1;
        int device = SDL_JoystickAttachVirtualEx(&controller);
        check(device >= 0, "Attach virtual gamepad");
        SDL_Joystick *joy = SDL_JoystickOpen(device);
        check(joy != nullptr, "Open virtual gamepad");
        // SDL ticks start near zero in every process. Repeated CI runs must not
        // reopen an earlier run's persisted handedness/scale preferences.
        fs::path data =
            fs::temp_directory_path() / ("mcu-ui-" + std::to_string(SDL_GetPerformanceCounter()));
        Options o;
        o.headless = true;
        o.software = true;
        o.realtime = false;
        o.menu = true;
        {
            auto instance = std::make_unique<App>(o, data);
            App &a = *instance;
            a.init();
            a.settings.autoResume = false;
            for (auto &entry : games()) {
                auto id = entry.id;
                std::string label = entry.shortTitle();
                if (id == "smb1" || id == "smb2" || id == "smb3")
                    check(label == "SMB " + id.substr(3), "Wear buttons launch the named game");
                else
                    check(entry.title.find(label) != std::string::npos,
                          "Compact title matches the same cartridge");
            }
            auto step = [&] {
                SDL_JoystickUpdate();
                a.events();
                a.input();
                a.tick();
                a.render();
            };
            auto press = [&](int b) {
                SDL_JoystickSetVirtualButton(joy, b, 1);
                for (int i = 0; i < 3; i++)
                    step();
                SDL_JoystickSetVirtualButton(joy, b, 0);
                for (int i = 0; i < 3; i++)
                    step();
            };
            for (int i = 0; i < 4; i++)
                step();
            check(a.activeTab() == 0, "Collection page is initial focus");
            for (int i = 1; i <= 6; i++) {
                press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
                check(a.activeTab() == i, "Shoulder reaches every options page");
            }
            press(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER);
            check(a.activeTab() == 0, "Options page wrap");
            press(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            check(a.activeTab() == 6, "Reverse page navigation");
            a.settings.language = 1;
            step();
            check(ImGui::GetDrawData()->TotalVtxCount > 100, "French interface renders");
            check(a.missingLocalizedGlyphs() == 0,
                  "Every localized character has a real font glyph");
            for (int language = 0; language < LocaleCount; ++language) {
                a.settings.language = language;
                a.scriptCommand("tab", "4");
                step();
                check(ImGui::GetDrawData()->TotalVtxCount > 100 &&
                          localeIndex(locale(language).code) == language,
                      "Localized controls and language selector render");
            }
            a.settings.language = 9;
            a.scriptCommand("tab", "0");
            step();
            std::vector<uint8_t> rom(32768, 0xea);
            const uint8_t code[] = {0x78, 0x18, 0xfb, 0xe2, 0x30, 0xa9, 0x0f, 0x8d, 0x00,
                                    0x21, 0xa9, 0x00, 0x8d, 0x21, 0x21, 0xa9, 0x1f, 0x8d,
                                    0x22, 0x21, 0xa9, 0x00, 0x8d, 0x22, 0x21, 0x9c, 0x2c,
                                    0x21, 0xee, 0x00, 0x00, 0x80, 0xfb};
            std::copy(std::begin(code), std::end(code), rom.begin());
            std::fill(rom.begin() + 0x7fc0, rom.begin() + 0x7fe0, 0);
            std::memcpy(rom.data() + 0x7fc0, "SUPER MARIOWORLD     ", 21);
            rom[0x7fd5] = 0x20;
            rom[0x7fd7] = 5;
            rom[0x7fd9] = 1;
            rom[0x7fdc] = rom[0x7fdd] = 255;
            rom[0x7ffc] = 0;
            rom[0x7ffd] = 0x80;
            // The recognised title exercises the importer; every program byte and pixel is
            // original.
            atomicWrite(data / "original-fixture.sfc", rom);
            a.library.import(data / "original-fixture.sfc");
            check(a.play("world", false), "Import and play original synthetic cartridge");
            for (int i = 0; i < 30; i++)
                step();
            check(!a.menu && a.core.frame > 0, "Gameplay advances after the menu closes");
            check(!a.core.native.empty() &&
                      (a.core.native[a.core.native.size() / 2] & 0xffffff) == 0xff0000,
                  "Synthetic native frame is visible after its startup blanking interval");
            // Exercise a hotkey on the direct-to-window path after a retained frame.
            a.settings.noticeSeconds = 0;
            a.settings.hintOpacity = 0;
            SDL_Event screenshot{};
            screenshot.type = SDL_KEYDOWN;
            screenshot.key.keysym.sym = SDLK_F12;
            a.pushEvent(screenshot);
            a.events();
            a.render(false);
            check(fs::is_directory(data / "screenshots"), "F12 works without an offscreen target");
            auto file = *fs::directory_iterator(data / "screenshots");
            auto *shot = SDL_LoadBMP(file.path().u8string().c_str());
            check(shot && shot->w == a.drawableWidth && shot->h == a.drawableHeight,
                  "Before-present capture keeps the full drawable");
            SDL_FreeSurface(shot);
            auto pausedFrame = a.core.frame;
            auto pausedNative = a.core.native;
            a.showSection(1);
            a.scriptCommand("examples", "1");
            for (int i = 0; i < 10; ++i)
                step();
            auto examples = data / "examples" / "world";
            auto *localCapture = SDL_LoadBMP((examples / "original.bmp").u8string().c_str());
            check(localCapture && localCapture->w == 384 && localCapture->h == 216 &&
                      a.core.frame == pausedFrame && a.core.native == pausedNative &&
                      !fs::exists(examples / "full-map.bmp") && !fs::exists(examples / "voxels.bmp"),
                  "Gallery captures the paused game and shows only supported views");
            SDL_FreeSurface(localCapture);
            a.toggleMenu();
            a.settings.noticeSeconds = 0;
            a.settings.view = 0;
            a.settings.background = 3;
            for (int i = 0; i < 300; ++i)
                a.finishFrame(30, 0, 1000. / 60.);
            check(a.resolutionScale() == .375f,
                  "Sustained work pressure adapts the real presenter");
            a.render();
            a.capture(data / "adaptive-original.bmp");
            auto *adapted = SDL_LoadBMP((data / "adaptive-original.bmp").u8string().c_str());
            check(adapted && adapted->w == 1280 && adapted->h == 720,
                  "Adaptive game buffers retain full output and UI dimensions");
            auto *rgba = SDL_ConvertSurfaceFormat(adapted, SDL_PIXELFORMAT_ARGB8888, 0);
            auto sample = [&](int x, int y) {
                return reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(rgba->pixels) +
                                                    y * rgba->pitch)[x];
            };
            check((sample(640, 360) & 0xffffff) == 0xff0000 &&
                      (sample(10, 360) & 0xffffff) != 0xff0000,
                  "Reduced game target preserves the native image and centered letterbox bounds");
            SDL_FreeSurface(rgba);
            SDL_FreeSurface(adapted);
            auto originalNative = a.core.native;
            a.settings.view = 2;
            a.settings.zoom = 1;
            a.settings.zoomOut = 0;
            for (unsigned y = 0; y < a.core.height; ++y)
                for (unsigned x = 0; x < a.core.width; ++x)
                    a.core.native[y * a.core.width + x] = ((x ^ y) & 1) ? 0xff17c943 : 0xffed703b;
            ++a.core.imageVersion;
            a.render();
            a.capture(data / "adaptive-exact-pixels.bmp");
            auto pixelImage = SDL_LoadBMP((data / "adaptive-exact-pixels.bmp").u8string().c_str());
            auto pixels = SDL_ConvertSurfaceFormat(pixelImage, SDL_PIXELFORMAT_ARGB8888, 0);
            bool exact = pixels != nullptr;
            int left = (1280 - int(a.core.width)) / 2, top = (720 - int(a.core.height)) / 2;
            for (unsigned y = 0; exact && y < a.core.height; ++y)
                for (unsigned x = 0; x < a.core.width; ++x)
                    if (reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(pixels->pixels) +
                                                     (top + y) * pixels->pitch)[left + x] !=
                        a.core.native[y * a.core.width + x]) {
                        exact = false;
                        break;
                    }
            check(exact, "Adaptive surroundings preserve every authoritative native pixel at exact "
                         "1:1 zoom");
            SDL_FreeSurface(pixels);
            SDL_FreeSurface(pixelImage);
            a.core.native = std::move(originalNative);
            ++a.core.imageVersion;
            a.settings.view = 0;
            a.settings.zoom = 0;
            a.render();
            a.scriptCommand("metrics", "reset");
            a.render();
            a.render();
            a.report(data / "scene-cache.json", 0);
            auto bytes = readFile(data / "scene-cache.json");
            std::string cached(bytes.begin(), bytes.end());
            check(cached.find("\"scene_reuses\":2") != std::string::npos &&
                      cached.find("\"texture_uploads\":0") != std::string::npos,
                  "Unchanged frames reuse scene pixels and avoid duplicate texture uploads");
            for (Uint32 type :
                 {Uint32(SDL_RENDER_TARGETS_RESET), Uint32(SDL_RENDER_DEVICE_RESET)}) {
                SDL_Event reset{};
                reset.type = type;
                SDL_PushEvent(&reset);
                a.events();
                a.render();
                auto file = data / ("graphics-reset-" + std::to_string(type) + ".bmp");
                a.capture(file);
                auto *image = SDL_LoadBMP(file.u8string().c_str());
                auto *pixels =
                    image ? SDL_ConvertSurfaceFormat(image, SDL_PIXELFORMAT_ARGB8888, 0) : nullptr;
                check(pixels &&
                          (reinterpret_cast<uint32_t *>(static_cast<uint8_t *>(pixels->pixels) +
                                                        360 * pixels->pitch)[640] &
                           0xffffff) == 0xff0000,
                      "Renderer reset invalidates caches and restores the native image");
                SDL_FreeSurface(pixels);
                SDL_FreeSurface(image);
                a.menu = true;
                a.render();
                check(ImGui::GetDrawData()->TotalVtxCount > 100,
                      "Renderer recovery also restores the options font and controls");
                a.menu = false;
            }
            a.settings.adaptiveResolution = false;
            a.finishFrame(30, 0, 1000. / 60.);
            a.render();
            check(a.resolutionScale() == 1.f,
                  "Manual quality restores full resolution immediately");
            a.settings.adaptiveResolution = true;
            a.settings.view = 1;
            a.settings.background = 0;
            press(SDL_CONTROLLER_BUTTON_BACK);
            uint64_t before = a.core.frame;
            for (int i = 0; i < 10; i++)
                step();
            check(a.menu && a.core.frame == before, "Menu pauses simulation");
            press(SDL_CONTROLLER_BUTTON_START);
            for (int i = 0; i < 5; i++)
                step();
            check(!a.menu && a.core.frame > before, "Controller resumes gameplay");
            auto resumedFrame = a.core.frame;
            a.showSection(0);
            for (int i = 0; i < 6; ++i)
                step();
            auto *nav = ImGui::GetCurrentContext()->NavWindow;
            auto current = ImGui::GetCurrentContext()->NavId;
            check(nav && current && a.activeTab() == 0, "Reopening the library restores focus");
            check(ImGui::GetCurrentContext()->NavCursorVisible, "First confirm is armed");
            check((ImGui::GetIO().BackendFlags & ImGuiBackendFlags_HasGamepad) != 0,
                  "The UI receives the active controller");
            auto card = ImHashStr("##preview", 0, ImHashStr("world", 0, nav->IDStack[0]));
            check(current == card, "The running game owns focus ahead of cartridge import");
            press(SDL_CONTROLLER_BUTTON_A);
            check(!a.menu && a.core.currentId == "world" && a.core.frame >= resumedFrame,
                  "Confirming the active card resumes without a restart or a dialog");
            a.settings.view = 1;
            press(SDL_CONTROLLER_BUTTON_LEFTSTICK);
            check(a.settings.view == 3, "Left stick click selects the existing stage atlas");
            press(SDL_CONTROLLER_BUTTON_LEFTSTICK);
            check(a.settings.view == 4, "Second stick click selects the full level map");
            press(SDL_CONTROLLER_BUTTON_LEFTSTICK);
            check(a.settings.view == 1, "Third stick click returns to panorama");
            SDL_Event shortcut{};
            shortcut.type = SDL_KEYDOWN;
            shortcut.key.keysym.sym = SDLK_5;
            shortcut.key.keysym.mod = KMOD_CTRL;
            SDL_PushEvent(&shortcut);
            a.events();
            check(a.settings.view == 4, "Ctrl+5 selects the full level map");
            a.settings.recommendedPicture();
            a.settings.hintOpacity = 0;
            a.settings.noticeSeconds = 0;
            // Reproduce a retained menu focus, as seen when launching straight
            // into a game before a normal visible menu frame has retired it.
            ImGui::SetWindowFocus("##menu");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_X, 1);
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 1);
            bool cleanGame = true;
            auto runFrame = a.core.frame;
            for (int i = 0; i < 80; ++i) {
                step();
                cleanGame &= ImGui::GetDrawData()->TotalVtxCount == 0 &&
                             GImGui->NavWindowingTarget == nullptr &&
                             GImGui->NavWindowingTargetAnim == nullptr;
            }
            check(cleanGame, "Holding run and right does not draw the menu switcher over play");
            check(a.core.frame == runFrame + 80, "Holding game controls advances each simulation step");
            check((a.core.buttons[0] & 130) == 130, "The fixture sends run and right to player one");
            press(SDL_CONTROLLER_BUTTON_BACK);
            press(SDL_CONTROLLER_BUTTON_START);
            step();
            check(!a.menu && ImGui::GetDrawData()->TotalVtxCount == 0 &&
                      GImGui->NavWindowingTarget == nullptr &&
                      GImGui->NavWindowingTargetAnim == nullptr,
                  "Returning from a menu with run held leaves no navigation overlay");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_X, 0);
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_DPAD_RIGHT, 0);
            step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_A, 1);
            step();
            check((a.core.buttons[0] & 1) != 0, "Bottom button maps to SNES B");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_A, 0);
            step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 1);
            press(SDL_CONTROLLER_BUTTON_DPAD_UP);
            check(a.settings.view == 2 && a.settings.zoom == 1 && a.settings.zoomOut == 0 &&
                      !a.core.buttons[0],
                  "Quick 1:1 camera chord does not leak movement into the game");
            press(SDL_CONTROLLER_BUTTON_DPAD_LEFT);
            check(a.settings.zoomOut == 1, "Quick zoom-out is edge triggered while held");
            press(SDL_CONTROLLER_BUTTON_DPAD_DOWN);
            check(a.settings.view == 4, "Quick chord reaches the entire loaded area");
            press(SDL_CONTROLLER_BUTTON_Y);
            check(a.settings.cameraMode == 1 && !a.settings.freeze,
                  "Quick chord follows the player");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_A, 1);
            step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 0);
            step();
            check(!(a.core.buttons[0] & 1), "Releasing R3 first cannot cause a jump");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_A, 0);
            step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 1);
            a.settings.rewindButton = 2;
            auto markedFrame = a.core.frame;
            press(SDL_CONTROLLER_BUTTON_LEFTSHOULDER);
            check(a.core.frame > markedFrame, "R3 and LB set a point without also rewinding");
            for (int i = 0; i < 4; ++i)
                step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 1);
            step();
            check(a.core.frame == markedFrame + 1 && !a.core.buttons[0],
                  "R3 and RB retry on the first tick without leaking a shoulder");
            step();
            check(a.core.frame == markedFrame + 2, "Holding retry does not continually restart");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, 0);
            step();
            a.scriptCommand("practice", "clear");
            a.settings.rewindButton = 0;
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_RIGHTSTICK, 0);
            step();
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 1);
            step();
            check((a.core.buttons[0] & (1 << 10)) != 0,
                  "Normal SNES L remains available outside quick controls");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_LEFTSHOULDER, 0);
            a.settings.cameraMode = 0;
            step();
            check(a.core.save(1), "Save from UI runtime");
            auto video = a.core.native;
            {
                auto initial = readFile(a.core.statePath(1));
                auto image = a.core.imageVersion, tick = a.core.frame;
                auto count = a.core.rewindCount();
                std::vector<uint32_t> pixels;
                unsigned w = 0, h = 0;
                check(a.core.slotPreview(1, pixels, w, h) && w > 0 && h > 0 &&
                          w <= 128 && h <= 128 && pixels.size() == w * h &&
                          pixels.front() == video.front(), "Slot preview samples the saved video");
                check(a.core.imageVersion == image && a.core.frame == tick &&
                          a.core.native == video && count == a.core.rewindCount(),
                      "Slot browsing leaves emulation and rewind untouched");
                check(!a.core.slotPreview(-1, pixels, w, h) && pixels.empty() && !h && !w &&
                          !a.core.slotPreview(10, pixels, w, h) && !a.core.save(-1) &&
                          !a.core.loadState(10), "Invalid slots are rejected");
                auto damaged = initial;
                damaged.back() ^= 1;
                atomicWrite(a.core.statePath(3), damaged);
                check(!a.core.slotPreview(3, pixels, w, h) && !a.core.loadState(3) &&
                          a.core.imageVersion == image, "Damaged preview and load fail closed");
                a.scriptCommand("quickSave", "1");
                check(fs::exists(a.core.statePath(2)) && initial == readFile(a.core.statePath(1)) &&
                          damaged == readFile(a.core.statePath(3)), "Quick save fills a gap");
                for (int i = 4; i <= 9; ++i)
                    atomicWrite(a.core.statePath(i), initial);
                auto revision = a.core.saveRevision;
                a.scriptCommand("quickSave", "1");
                check(revision == a.core.saveRevision, "Full slots never wrap or overwrite");
                auto settings = a.settings;
                a.settings.volume = 11;
                a.settings.cameraX = 91;
                a.scriptCommand("look", "4");
                a.settings.volume = 35;
                a.scriptCommand("lookBack", "1");
                check(a.settings.volume == 35 && a.settings.cameraX == 91 &&
                          a.settings.view == settings.view, "Picture undo preserves subsequent audio edits");
                a.scriptCommand("lookBack", "1");
                check(a.settings.volumeMode == 2, "Picture comparison toggles back");
                a.settings.questPassthrough = true;
                a.settings.questHandTracking = false;
                for (int mode : {0, 4, 6}) {
                    a.settings.theater(mode);
                    check(a.settings.questMode == mode && a.settings.questPassthrough &&
                              !a.settings.questHandTracking && a.settings.questAdaptive &&
                              a.settings.performanceReserve >= 35, "XR preset preserves input and passthrough");
                }
                a.settings = settings;
                Practice drill;
                check(drill.mark(a.core) && !drill.finish(a.core), "Zero-frame runs cannot win");
                for (int n = 0; n < 5; ++n)
                    a.core.tick();
                auto later = a.core.native;
                check(drill.elapsed(a.core) == 5 && drill.finish(a.core) && drill.best == 5,
                      "Practice uses the emulated clock");
                check(drill.jump(a.core) && a.core.frame == tick && a.core.native == video &&
                          drill.attempts == 2 && drill.canUndo(a.core), "Retry restores the start");
                check(!drill.jump(a.core, 3) && drill.canUndo(a.core) && drill.back(a.core) &&
                          a.core.frame == tick + 5 && a.core.native == later && !drill.back(a.core),
                      "Failed load keeps the previous undo and restores it exactly once");
                check(drill.jump(a.core, 1) && !drill.running && drill.back(a.core) &&
                          a.core.frame == tick + 5, "Undo an explicit slot load");
                check(drill.jump(a.core), "Retry after undo");
                a.core.tick();
                drill.clean = false;
                check(drill.finish(a.core) && drill.last == 1 && drill.best == 5,
                      "Assisted runs cannot replace a clean record");
                auto id = a.core.currentId;
                a.core.currentId = "another";
                check(!drill.marked(a.core) && !drill.back(a.core) && !drill.jump(a.core),
                      "Cartridges with multiple games cannot share practice states");
                a.core.currentId = id;
                a.scriptCommand("practice", "mark");
                a.core.tick();
                a.scriptCommand("practice", "retry");
                check(a.core.frame == tick + 1, "Application retry returns to the marker");
                a.scriptCommand("practice", "undo");
                check(a.core.frame == tick + 2, "Application undo returns to the abandoned attempt");
                a.scriptCommand("practice", "clear");
                a.scriptCommand("tab", "3");
                a.menu = true;
                for (int i = 0; i < 5; ++i)
                    a.render();
                a.menu = false;
                a.scriptCommand("tab", "0");
                check(a.core.frame == tick + 2, "Drawing a mixed save gallery leaves the game paused");
                auto before = a.core.frame;
                check(a.core.save(2) && readFile(a.core.statePath(2, true)) == initial,
                      "An overwrite keeps the previous complete file");
                auto prior = a.core.statePath(2, true);
                auto active = a.core.statePath(2);
                atomicWrite(active, damaged);
                check(a.core.save(2) && readFile(prior) == initial,
                      "A broken current slot cannot replace a good backup");
                check(!a.core.loadState(-1, true) && !a.core.loadState(10, true),
                      "Recovery uses bounded slots");
                a.scriptCommand("loadPrevious", "2");
                check(a.core.frame == tick && a.core.native == video, "Previous save is playable");
                a.scriptCommand("practice", "undo");
                check(a.core.frame == before && readFile(prior) == initial, "Undo recovery is non-destructive");
                a.scriptCommand("tab", "3");
                a.scriptCommand("previousSaves", "1");
                a.menu = true;
                for (int i = 0; i < 3; ++i)
                    a.render();
                a.menu = false;
                a.scriptCommand("tab", "0");
                a.scriptCommand("previousSaves", "0");
                Practice repeat;
                check(repeat.mark(a.core) && !repeat.startLoop(a.core), "No zero-length loop");
                for (int n = 0; n < 36; ++n)
                    a.core.tick();
                auto endpoint = a.core.native;
                check(repeat.startLoop(a.core) && repeat.loopFrames == 36 && a.core.frame == before,
                      "Loop restarts at the exact marker");
                for (int n = 0; n < 36; ++n) {
                    if (repeat.repeatIfDue(a.core))
                        throw std::runtime_error("Loop ended early");
                    a.core.tick();
                }
                check(repeat.repeatIfDue(a.core) && repeat.attempts == 3 && !repeat.best &&
                          a.core.frame == before, "Automatic laps do not score personal bests");
                check(repeat.back(a.core) && a.core.frame == before + 36 &&
                          a.core.native == endpoint && !repeat.loopFrames, "Undo returns to the chosen end");
                for (int n = 0; n < 5; ++n)
                    a.core.tick();
                auto end = a.core.frame;
                check(repeat.rewind(a.core, true) && repeat.rewind(a.core, false) && !repeat.clean &&
                          a.core.frame == end - 2, "Rewind one gesture with a single undo point");
                check(repeat.back(a.core) && a.core.frame == end && !repeat.canUndo(a.core),
                      "Undo restores the beginning of a rewind, once");
            }
            for (int i = 0; i < 12; i++)
                step();
            check(a.core.loadState(1) && a.core.native == video,
                  "Saved framebuffer restores immediately");
            a.scriptCommand("metrics", "reset");
            for (int i = 0; i < 3; ++i)
                step();
            a.scriptCommand("report", (data / "metrics.json").u8string());
            auto reportBytes = readFile(data / "metrics.json");
            std::string report(reportBytes.begin(), reportBytes.end());
            check(a.core.frame > 3 && report.find("\"simulation_ticks\":3,") != std::string::npos &&
                      report.find("\"presentation_frames\":3,") != std::string::npos &&
                      report.find("\"frame_interval_ms_p95\":") != std::string::npos,
                  "Measurement resets count actual ticks and presentations after state restore");
            press(SDL_CONTROLLER_BUTTON_BACK);
            press(SDL_CONTROLLER_BUTTON_B);
            check(!a.menu, "Controller back returns to gameplay");
            // Unplug while an edge-triggered button is held, then reconnect with
            // that button down. Its first press must not inherit the old device's edge.
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_BACK, 1);
            step();
            check(a.menu, "Held Back opens the pause menu before disconnect");
            SDL_JoystickClose(joy);
            joy = nullptr;
            SDL_JoystickDetachVirtual(device);
            for (int i = 0; i < 4; i++)
                step();
            check(a.core.loaded, "Disconnect does not unload the cartridge");
            device = SDL_JoystickAttachVirtualEx(&controller);
            joy = SDL_JoystickOpen(device);
            check(joy != nullptr, "Replacement gamepad reconnects");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_BACK, 1);
            step();
            check(!a.menu, "Replacement controller receives its first Back press");
            SDL_JoystickSetVirtualButton(joy, SDL_CONTROLLER_BUTTON_BACK, 0);
            step();
            SDL_JoystickClose(joy);
            joy = nullptr;
            SDL_JoystickDetachVirtual(device);
            step();
        }
        fs::path fresh = data / "fresh-default-folder";
        atomicWrite(fresh / "original-fixture.sfc", readFile(data / "original-fixture.sfc"));
        {
            auto instance = std::make_unique<App>(o, fresh);
            App &restored = *instance;
            restored.init();
            check(restored.gameAvailable("world") && restored.availableGames() == 1,
                  "A cartridge in the default local folder imports without manual configuration");
            check(restored.importFolder() == fresh,
                  "File picker opens the exact local cartridge folder");
            restored.settings.autoResume = true;
            check(restored.play("world", false), "Load a cartridge for automatic recovery");
            for (int i = 0; i < 20; ++i)
                restored.core.tick();
            auto point = restored.core.frame;
            auto image = restored.core.native;
            check(restored.core.save(0), "Write an initial resume file");
            restored.core.tick();
            restored.core.unload();
            auto path = restored.core.statePath(0);
            atomicWrite(path, {0, 1, 2});
            check(restored.play("world", true) && restored.core.recovered && restored.core.resumed &&
                      restored.core.frame == point && restored.core.native == image,
                  "Damaged automatic resume falls back to the last valid checkpoint");
            restored.settings.autoResume = false;
            restored.core.unload();
            check(restored.play("world", false) && !restored.core.recovered && !restored.core.resumed,
                  "An explicit fresh boot skips both generations");
        }
        Settings persisted;
        persisted.dataDir = data;
        Library savedLibrary;
        persisted.load(savedLibrary);
        check(persisted.language == 9, "Korean language survives the settings round trip");
        check(localeIndex("pt-BR") == 6 && localeIndex("zh_CN") == 8 &&
                  localeIndex("unknown") == -1,
              "System locale variants resolve correctly");
        {
            Options phone = o;
            phone.mobilePreview = true;
            phone.width = 1080;
            phone.height = 2400;
            phone.mobileDensity = 3;
            phone.mobileInsets = {0, 80, 0, 70};
            auto instance = std::make_unique<App>(phone, data / "mobile");
            App &mobile = *instance;
            mobile.init();
            mobile.settings.autoResume = true;
            mobile.settings.touchMode = 1;
            mobile.settings.touchPlacement = 0;
            mobile.library.import(data / "original-fixture.sfc");
            check(mobile.play("world", false), "Touch runtime loads the original public fixture");
            auto step = [&] {
                mobile.events();
                mobile.input();
                mobile.tick();
                mobile.render();
            };
            for (int i = 0; i < 4; ++i)
                step();
            auto layout = mobileLayout(1080, 2400, 3, {0, 80, 0, 70}, 100, 0, false, true);
            auto finger = [&](int64_t id, int action, Uint32 type, float position = .5f) {
                for (int i = 0; i < layout.count; ++i)
                    if (layout.buttons[i].action == action) {
                        auto r = layout.buttons[i].rect;
                        SDL_Event event{};
                        event.type = type;
                        event.tfinger.fingerId = id;
                        event.tfinger.x = (r.x + r.w * position) / 1080.f;
                        event.tfinger.y = (r.y + r.h * .5f) / 2400.f;
                        SDL_PushEvent(&event);
                        return;
                    }
            };
            finger(1, TouchDpad, SDL_FINGERDOWN, .9f);
            finger(2, 1, SDL_FINGERDOWN);
            finger(3, 0, SDL_FINGERDOWN);
            step();
            check(mobile.core.buttons[0] == 131,
                  "SDL multi-touch moves, runs and jumps in the real input path");
            finger(4, TouchMenu, SDL_FINGERDOWN);
            step();
            auto paused = mobile.core.frame;
            for (int i = 0; i < 3; ++i)
                step();
            check(mobile.menu && mobile.core.frame == paused && !mobile.core.buttons[0],
                  "Touch pause stops the game and releases every held button");
            mobile.toggleMenu();
            step();
            check(!mobile.core.buttons[0], "Resuming cannot revive stale fingers");
            SDL_Event back{};
            back.type = SDL_KEYDOWN;
            back.key.keysym.sym = SDLK_AC_BACK;
            SDL_PushEvent(&back);
            step();
            check(mobile.menu, "Android Back opens a paused menu");
            back.key.repeat = 1;
            SDL_PushEvent(&back);
            step();
            check(mobile.menu, "A held Back key cannot repeatedly toggle pause");
            back.key.repeat = 0;
            SDL_PushEvent(&back);
            step();
            check(!mobile.menu, "A new Back press resumes the game");
            finger(7, 0, SDL_FINGERDOWN);
            finger(7, 0, SDL_FINGERUP);
            mobile.events();
            mobile.input();
            mobile.input();
            step();
            check((mobile.core.buttons[0] & 1) != 0,
                  "A quick down/up in one event batch reaches one native tick");
            step();
            check(!mobile.core.buttons[0], "A quick tap releases on the following tick");
            finger(11, 1, SDL_FINGERDOWN);
            step();
            finger(12, 0, SDL_FINGERDOWN);
            finger(12, 0, SDL_FINGERUP);
            finger(11, 1, SDL_FINGERUP);
            step();
            check((mobile.core.buttons[0] & 3) == 1, "A released run does not stick to another finger's tap");
            mobile.tick();
            check(!mobile.core.buttons[0], "Catch-up ticks do not duplicate a tap");
            finger(5, 0, SDL_FINGERDOWN);
            step();
            SDL_Event background{};
            background.type = SDL_APP_WILLENTERBACKGROUND;
            SDL_PushEvent(&background);
            step();
            check(!mobile.core.buttons[0] && fs::exists(mobile.core.statePath(0)),
                  "Backgrounding releases touch input and saves the resume slot");
            auto checkpointPath = mobile.core.statePath(0);
            fs::last_write_time(checkpointPath, fs::last_write_time(checkpointPath) -
                                                    std::chrono::hours(2));
            auto savedTime = fs::last_write_time(checkpointPath);
            background.type = SDL_APP_DIDENTERBACKGROUND;
            SDL_PushEvent(&background);
            step();
            check(fs::last_write_time(checkpointPath) == savedTime,
                  "The second Android suspend notification reuses the completed checkpoint");
            auto backgroundFrame = mobile.core.frame;
            mobile.settings.pauseFocus = false;
            mobile.tick();
            check(mobile.core.frame == backgroundFrame,
                  "Android backgrounding stops simulation independently of desktop focus "
                  "preferences");
            SDL_Event foreground{};
            foreground.type = SDL_APP_DIDENTERFOREGROUND;
            SDL_PushEvent(&foreground);
            step();
            check(mobile.core.loaded && mobile.focused && !mobile.core.buttons[0],
                  "Foreground resumes with the cartridge and neutral controls");
            auto checkpointImage = mobile.core.native;
            SDL_Event checkpoint{};
            checkpoint.type = SDL_USEREVENT;
            checkpoint.user.code = AndroidCheckpointEvent;
            checkpoint.user.data1 = reinterpret_cast<void *>(uintptr_t(1));
            SDL_PushEvent(&checkpoint);
            step();
            check(mobile.backgrounded && mobile.core.loadState(0) &&
                      mobile.core.native == checkpointImage,
                  "The pre-pause event checkpoints the latest exact native image on the emulation "
                  "thread");
            SDL_PushEvent(&foreground);
            step();
            mobile.settings.touchScale = 140;
            mobile.settings.touchOpacity = 20;
            mobile.settings.touchPlacement = 2;
            mobile.settings.touchLeftHanded = true;
            mobile.settings.mobileOrientation = 2;
            mobile.settings.mobileKeepAwake = false;
            mobile.settings.save(mobile.library);
            Settings roundtrip;
            roundtrip.dataDir = data / "mobile";
            Library cartridges;
            roundtrip.load(cartridges);
            check(roundtrip.touchScale == 140 && roundtrip.touchOpacity == 20 &&
                      roundtrip.touchPlacement == 2 && roundtrip.touchLeftHanded &&
                      roundtrip.mobileOrientation == 2 && !roundtrip.mobileKeepAwake,
                  "Mobile display and touch preferences survive a restart");
            mobile.core.unload();
            mobile.settings.watchCurve = 2;
            SDL_PushEvent(&checkpoint);
            step();
            roundtrip.load(cartridges);
            check(roundtrip.watchCurve == 2, "Leaving the library persists options before starting a game");
        }
        SDL_Quit();
        std::cout << checks << " controller/UI checks passed\n";
        return 0;
    } catch (const std::exception &e) {
        std::cerr << "UI FAIL after " << checks << ": " << e.what() << '\n';
        return 1;
    }
}
