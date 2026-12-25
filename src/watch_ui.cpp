#define IMGUI_DEFINE_MATH_OPERATORS
#include "app.h"
#include <imgui_internal.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
namespace mcu {
// Use the blank strip above a panoramic map for a flat live camera. Position
// the pointer in lens coordinates, never in unprojected canvas coordinates.
void App::atlasFocus(int width, int height) {
    auto &cv = world.canvas;
    if (!world.expanded || !world.complete.ready || cv.worldWidth <= 0 || cv.worldHeight <= 0 ||
        !core.width || !core.height)
        return;
    float top = (world.complete.y - cv.y) / cv.worldHeight;
    float center = (world.scene.cameraX + core.width * .5f - cv.x) / cv.worldWidth;
    if (top >= 1 || center < 0 || center > 1)
        return;
    float side = float(std::min(width, height));
    float y = (height - side) * .5f + side * WatchFocusTop;
    float bottom = top <= 0 ? 0.f : std::min(watchMesh.project(.5f, top).y, watchMesh.project(.25f, top).y);
    float h = std::min(side * WatchFocusHeight, bottom - y - side * .06f);
    if (h < side * .18f) {
        // Tall maps have no safe strip for an inset. Trace the real camera in
        // the same lens space as the terrain, including curved edges.
        auto u = [&](float x) { return std::clamp(float((x - cv.x) / cv.worldWidth), 0.f, 1.f); };
        auto v = [&](float y) { return std::clamp(float((y - cv.y) / cv.worldHeight), 0.f, 1.f); };
        float left = u(world.scene.cameraX), right = u(world.scene.cameraX + float(core.width));
        float upper = v(world.scene.cameraY), lower = v(world.scene.cameraY + float(core.height));
        if (right <= left || lower <= upper)
            return;
        SDL_FPoint outline[33];
        for (int i = 0; i < 8; ++i) {
            float t = i / 8.f;
            outline[i] = watchMesh.project(left + t * (right - left), upper);
            outline[i + 8] = watchMesh.project(right, upper + t * (lower - upper));
            outline[i + 16] = watchMesh.project(right - t * (right - left), lower);
            outline[i + 24] = watchMesh.project(left, lower - t * (lower - upper));
        }
        outline[32] = outline[0];
        SDL_FPoint shadow[33];
        for (int i = 0; i <= 32; ++i)
            shadow[i] = {outline[i].x + 1, outline[i].y + 1};
        SDL_SetRenderDrawColor(renderer, 7, 23, 36, 255);
        SDL_RenderDrawLinesF(renderer, shadow, 33);
        SDL_SetRenderDrawColor(renderer, 145, 247, 209, 255);
        focusOutline = SDL_RenderDrawLinesF(renderer, outline, 33) == 0;
        return;
    }
    ensureNative();
    if (!nativeTex)
        return;
    float w = h * 8 / 7;
    SDL_FRect dst{(width - w) * .5f, y, w, h};
    SDL_FRect frame{dst.x - 2, dst.y - 2, w + 4, h + 4};
    SDL_SetRenderDrawColor(renderer, 145, 247, 209, 255);
    SDL_RenderFillRectF(renderer, &frame);
    SDL_RenderCopyF(renderer, nativeTex, nullptr, &dst);
    auto at = watchMesh.project(center, top);
    float r = std::max(2.f, side * .012f);
    for (int i = 0; i <= int(r); ++i) {
        float line = at.y - r - 3 + i;
        SDL_RenderDrawLineF(renderer, at.x - r + i, line, at.x + r - i, line);
    }
    focusDrawn = true;
}
bool App::watchEvent(const SDL_Event &e) {
    if (!watchActive() || e.type != SDL_USEREVENT || e.user.code != RotaryEvent)
        return false;
    float delta = float(reinterpret_cast<intptr_t>(e.user.data1)) * .001f;
    if (menu || !core.loaded) {
        auto &context = *ImGui::GetCurrentContext();
        if (!guideOpen && !context.OpenPopupStack.empty() && context.OpenPopupStack.back().Window) {
            auto window = context.OpenPopupStack.back().Window;
            ImGui::SetScrollY(window, window->Scroll.y - delta * 48 * density);
        } else
            watchScrollPending -= delta * 48 * density;
    } else {
        zoomFeedbackUntil = SDL_GetTicks64() + 1100;
        settings.watchZoom = int(std::lround(1000 * crownZoom(settings.watchZoom * .001f, delta,
                                                              settings.watchCrownSensitivity,
                                                              settings.watchCrownReverse)));
        dirty = true;
    }
    return true;
}
// A brief bezel gauge leaves the live focus and all touch targets clear.
// The mint part of the track marks the unwarped range of the selected lens.
void App::watchZoomFeedback() {
    auto now = SDL_GetTicks64();
    if (now >= zoomFeedbackUntil)
        return;
    auto *draw = ImGui::GetForegroundDrawList();
    auto size = ImGui::GetIO().DisplaySize;
    const float side = std::min(size.x, size.y);
    const float fade = std::min(1.f, float(zoomFeedbackUntil - now) / 220.f);
    auto ink = [fade](int r, int g, int b, int a = 255) {
        return IM_COL32(r, g, b, int(a * fade));
    };
    float x = size.x * .5f, y = size.y * .5f + side * .447f;
    float half = side * .14f, radius = side * .024f;
    draw->AddRectFilled({x - half, y - radius}, {x + half, y + radius},
                        ink(6, 17, 28, 232), radius);
    float left = x - half + radius, right = x + side * .013f;
    auto pos = [&](float t) { return left + (right - left) * t; };
    float start = watchRound() && settings.watchCurve ? WatchFlatStart : 0.f;
    draw->AddLine({left, y}, {right, y}, ink(95, 137, 176), side * .009f);
    draw->AddLine({pos(start), y}, {right, y}, ink(91, 243, 182), side * .009f);
    draw->AddCircleFilled({pos(watchZoomCurrent), y}, side * .013f, ink(248, 248, 245));
    char value[8];
    std::snprintf(value, sizeof(value), "%d%%", (settings.watchZoom + 5) / 10);
    draw->AddText(ImGui::GetFont(), side * .033f, {right + side * .024f, y - side * .017f},
                  ink(240, 249, 255), value);
}
void App::watchMenu() {
    auto &io = ImGui::GetIO();
    float side = std::min(io.DisplaySize.x, io.DisplaySize.y);
    float x = (io.DisplaySize.x - side) * .5f, y = (io.DisplaySize.y - side) * .5f;
    auto art = ImGui::GetBackgroundDrawList();
    art->AddCircleFilled({x + side * .5f, y + side * .5f}, side * .49f, IM_COL32(14, 28, 43, 250),
                         64);
    art->AddCircle({x + side * .5f, y + side * .5f}, side * .485f, IM_COL32(85, 173, 156, 150), 64,
                   side * .008f);
    ImGui::SetNextWindowPos(
        {x + side * (watchRound() ? .16f : .04f), y + side * (watchRound() ? .14f : .04f)},
        ImGuiCond_Always);
    ImGui::SetNextWindowSize(
        {side * (watchRound() ? .68f : .92f), side * (watchRound() ? .72f : .92f)},
        ImGuiCond_Always);
    ImGui::Begin("##menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBackground);
    ImGui::SetWindowFontScale(settings.uiScale * .01f);
    const char *sections[] = {"Collection",    "Screen",   "Camera & scenery",
                              "Saves & sound", "Controls", "About"};
    tab = std::clamp(tab, 0, 5);
    const float unit = uiUnit();
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {10 * unit, 6 * unit});
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {6 * unit, 5 * unit});
    ImGui::PushStyleVar(ImGuiStyleVar_ScrollbarSize, 12 * unit);
    ImGui::SetNextItemWidth(-1);
    const auto nav = ImGui::GetCursorScreenPos();
    ImGui::SetNextWindowPos({nav.x, nav.y + ImGui::GetFrameHeight()});
    ImGui::SetNextWindowSize({ImGui::GetContentRegionAvail().x, side * .49f});
    if (ImGui::BeginCombo("##watch-section", tr(sections[tab]))) {
        for (int i = 0; i < IM_ARRAYSIZE(sections); ++i) {
            if (ImGui::Selectable(tr(sections[i]), tab == i, 0, {0, 32 * unit})) {
                tab = i;
                focusPage = true;
                watchScrollPending = 0;
            }
            if (tab == i)
                ImGui::SetItemDefaultFocus();
        }
        ImGui::EndCombo();
    }
    ImGui::Separator();
    float footer = core.loaded ? 42 * unit + ImGui::GetStyle().ItemSpacing.y * 2 : 0;
    ImGui::BeginChild("page", {0, -footer}, ImGuiChildFlags_None);
    if (focusPage) {
        ImGui::SetScrollY(0);
        focusPage = false;
    }
    if (!guideOpen && watchScrollPending) {
        ImGui::SetScrollY(ImGui::GetScrollY() + watchScrollPending);
        watchScrollPending = 0;
    }
    if (tab == 0) {
        ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 18 * unit);
        ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, unit);
        for (const auto &game : games()) {
            ImGui::PushID(game.id.c_str());
            bool resume = core.loaded && core.currentId == game.id;
            bool available = resume || gameAvailable(game.id);
            ImGui::BeginDisabled(!available);
            const ImVec4 accent = settings.highContrast ? ImVec4(1, 1, 1, 1) :
                ImGui::ColorConvertU32ToFloat4(IM_COL32((game.colour >> 16) & 255,
                    (game.colour >> 8) & 255, game.colour & 255, 255));
            const ImVec4 base(.045f, .075f, .11f, 1);
            ImGui::PushStyleColor(ImGuiCol_Border, ImLerp(base, accent, .8f));
            ImGui::PushStyleColor(ImGuiCol_Button, ImLerp(base, accent, resume ? .35f : .15f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImLerp(base, accent, .29f));
            ImGui::PushStyleColor(ImGuiCol_ButtonActive, ImLerp(base, accent, .38f));
            if (ImGui::Button(tr(game.shortTitle()), {-1, 40 * unit}))
                selectGame(game);
            ImGui::PopStyleColor(4);
            ImGui::EndDisabled();
            ImGui::PopID();
        }
        ImGui::PopStyleVar(2);
        if (availableGames() < 6) {
            ImGui::TextWrapped("%s", tr("Import required"));
            if (button("Choose cartridge..."))
                androidChooseRom(locale(settings.language).code);
            if (button("Check transferred cartridges"))
                androidCheckInbox(locale(settings.language).code);
        }
        defaultsButton(Defaults::All);
        if (button("Quit"))
            request(4);
    } else
        optionsUi();
    ImGui::EndChild();
    if (core.loaded) {
        ImGui::Separator();
        if (ImGui::Button(tr("Resume"), {-1, 40 * unit}))
            toggleMenu();
    }
    ImGui::PopStyleVar(3);
    ImGui::End();
}
void App::watchOptions() {
    if (!watchActive())
        return;
    if (tab == 5) {
        softwareOptions();
        ImGui::TextWrapped("Mario Compilation Ultra");
        ImGui::TextUnformatted(MCU_VERSION);
        if (button("Open guide"))
            androidOpenGuide(locale(settings.language).code, true);
        ImGui::TextWrapped(
            "%s", tr("Watch tests use touch and rotary input events on a Galaxy Watch8 Classic. "
                     "Comfort and long-session performance still need evaluation."));
        ImGui::TextWrapped("%s",
                           tr("Original code: MIT · Snes9x: noncommercial licence · SDL2/zlib: "
                              "zlib · Dear ImGui: MIT · font: SIL OFL. The bundled licences and "
                              "corresponding sources accompany the release."));
        return;
    }
    if (tab == 4) {
        choice("Touch controls", settings.touchMode, {"Automatic", "Always visible", "Hidden"});
        slider("Watch button size", settings.watchTouchScale, 70, 110, "%d%%");
        slider("Touch opacity", settings.touchOpacity, 20, 100, "%d%%");
        tick("Left-handed controls", settings.touchLeftHanded);
        tick("Touch vibration", settings.touchHaptics);
        choice("Gamepad layout", settings.padLayout,
               {"SNES layout", "Alternate jump", "Alternate run"});
        slider("Gamepad dead zone", settings.deadzone, 5, 60, "%d%%");
        languageControl();
        tick("High contrast", settings.highContrast);
        tick("Illustrated setting help", settings.help);
        return;
    }
    if (tab == 2) {
        choice("Backdrop", settings.background,
               {"Soft scenery", "Sharp scenery", "Midnight", "Black"});
        slider("Blur", settings.blur, 0, 48);
        slider("Brightness", settings.brightness, 10, 100);
        tick("Player locator", settings.locator);
        tick("Preview placed enemies", settings.enemyPreview);
        tick("Preview bosses", settings.bossPreview);
        tick("Preview moving platforms and objects", settings.objectPreview);
        slider("Preview opacity", settings.enemyOpacity, 5, 90, "%d%%");
        return;
    }
    if (tab != 1)
        return;
    ImGui::TextColored({.5f, .87f, .74f, 1}, "%s", tr("Watch view"));
    choice("Pixel volume", settings.volumeMode, {"Original 2D", "Pixel relief", "Voxels"});
    if (settings.volumeMode) {
        slider("Voxel thickness", settings.volumeDepth, 1, 16, "%d px");
        slider("Layer spacing", settings.volumeSpacing, 1, 12, "%d px");
        if (settings.volumeMode == 2)
            tick("Rounded voxel shapes", settings.volumeRound);
        if (button("Center volume camera"))
            centerVolume();
    }
    int percentage = settings.watchZoom / 10;
    if (slider("Watch zoom", percentage, 0, 100, "%d%%"))
        settings.watchZoom = percentage * 10;
    if (button("Full level map"))
        settings.watchZoom = 0;
    if (button("Original framing"))
        settings.watchZoom = 1000;
    tick("Live close-up in atlas", settings.inset);
    slider("Crown sensitivity", settings.watchCrownSensitivity, 25, 250, "%d%%");
    tick("Reverse crown", settings.watchCrownReverse);
    ImGui::TextWrapped("%s", tr(mobileDisplay.rotary
                                    ? "Crown or bezel detected"
                                    : "Crown zoom, when available; touch zoom always works"));
    tick("Automatic quality", settings.adaptiveResolution);
    choice("Quality", settings.quality, {"Lightweight", "Balanced", "Ultra"});
    slider("Performance reserve", settings.performanceReserve, 15, 45, "%d%%");
    tick("React to device heat", settings.thermalAware);
    ImGui::Separator();
}
} // namespace mcu
