#define IMGUI_DEFINE_MATH_OPERATORS
#include "app.h"
#include <imgui_internal.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>

namespace mcu {
static std::string duration(uint64_t ticks, double fps) {
    if (!ticks)
        return "–";
    auto cs = std::llround(100. * ticks / std::max(1., fps));
    char result[48];
    std::snprintf(result, sizeof(result), "%lld:%02lld.%02lld", cs / 6000, cs / 100 % 60, cs % 100);
    return result;
}

void App::syncAfterRestore() {
    world.reset();
    volumeScene.clear();
    lastCompose = ~uint64_t(0);
    bootstrap = false;
    releaseInput = true;
    touch.clear();
    volumeFinger.reset();
    pendingTouchButtons = 0;
    core.buttons[0] = core.buttons[1] = 0;
    dirty = true;
}

void App::sessionAction(const std::string &action, int slot) {
    if (!core.loaded)
        return;
    if (action == "clear") {
        practice = {};
        return;
    }
    if (action == "load") {
        if (slot < 0 || slot > 9 || !practice.jump(core, slot)) {
            notify(tr("Save operation failed."));
            return;
        }
        syncAfterRestore();
        return;
    }
    if (action == "finish") {
        if (practice.finish(core))
            notify(std::string(tr("Last time")) + "  " + duration(practice.last, core.fps) +
                   "   ·   " + tr("Best time") + "  " + duration(practice.best, core.fps));
        return;
    }
    if (action == "retry" && !practice.marked(core)) {
        notify(tr("Set a start point"));
        return;
    }
    if (action == "undo" && !practice.canUndo(core))
        return;
    bool ok = action == "mark" ? practice.mark(core)
              : action == "retry" ? practice.jump(core)
              : action == "undo" && practice.back(core);
    if (!ok) {
        notify(tr("Save operation failed."));
        return;
    }
    if (action != "mark")
        syncAfterRestore();
    if (menu)
        toggleMenu();
    if (action == "undo")
        notify(tr("State restored"));
}

void App::practiceClock() {
    auto time = duration(practice.elapsed(core), core.fps);
    auto text = std::string(practice.clean ? "" : "* ") + (watchActive() ? "" :
        "#" + std::to_string(practice.attempts) + "   ") + time;
    float font = ImGui::GetFontSize();
    auto size = ImGui::CalcTextSize(text.c_str());
    auto screen = ImGui::GetIO().DisplaySize;
    ImVec2 at{(screen.x - size.x) * .5f, watchActive() ? screen.y * .68f : font * .8f};
    auto *d = ImGui::GetForegroundDrawList();
    d->AddRectFilled(at - ImVec2{font * .6f, font * .25f},
                     at + size + ImVec2{font * .6f, font * .25f}, IM_COL32(8, 21, 32, 220), font * .5f);
    d->AddText(at, practice.clean ? IM_COL32(138, 255, 207, 255) : IM_COL32(255, 201, 114, 255),
               text.c_str());
}

void App::practiceUi() {
    auto w = ImGui::GetContentRegionAvail().x;
    auto gap = ImGui::GetStyle().ItemSpacing.x;
    bool wide = w > 42 * ImGui::GetFontSize();
    if (practice.marked(core))
        ImGui::SetNextItemOpen(true, ImGuiCond_Once);
    if (ImGui::CollapsingHeader(tr("Practice"))) {
        const bool marked = practice.marked(core);
        if (marked) {
            ImGui::TextColored({.52f, .94f, .76f, 1}, "#%llu   %s",
                               (unsigned long long)practice.attempts,
                               duration(practice.elapsed(core), core.fps).c_str());
            ImGui::TextWrapped("%s  %s   ·   %s  %s", tr("Last time"),
                               duration(practice.last, core.fps).c_str(), tr("Best time"),
                               duration(practice.best, core.fps).c_str());
        }
        if (!watchActive() || marked)
            ImGui::TextWrapped("%s", tr("Points last until restart. Rewound runs do not count towards your best time."));
        ImVec2 size{wide && marked ? (w - gap * 2) / (3 * uiUnit()) : -1.f, 0};
        if (marked) {
            if (button("Try again", nullptr, size))
                sessionAction("retry");
            if (wide)
                ImGui::SameLine();
            ImGui::BeginDisabled(!practice.elapsed(core));
            if (button("Stop timer", nullptr, size))
                sessionAction("finish");
            ImGui::EndDisabled();
            if (wide)
                ImGui::SameLine();
        }
        if (button(marked ? "Move start point" : "Set a start point", nullptr, size))
            sessionAction("mark");
        if (marked && button("End practice", nullptr, {-1, 0}))
            sessionAction("clear");
        if (!mobileActive() && wide)
            ImGui::TextWrapped("Ctrl+P  %s     Ctrl+R  %s     Ctrl+T  %s",
                                tr("Set a start point"), tr("Try again"), tr("Stop timer"));
    }
    if (practice.canUndo(core) && button("Undo load or retry", nullptr, {-1, 0}))
        sessionAction("undo");
    ImGui::Separator();
}

void App::saveFirstFree() {
    if (!core.loaded)
        return;
    for (int i = 1; i <= 9; ++i) {
        std::error_code ec;
        bool exists = fs::exists(core.statePath(i), ec);
        if (ec || exists)
            continue;
        fileStatus.clear();
        if (core.save(i))
            notify(std::string(tr("State saved")) + "   ·   " + tr("Slot") + " " + std::to_string(i));
        else
            notify(tr("Save operation failed."));
        return;
    }
    notify(tr("All slots are full."));
}

void App::clearSlotImages() {
    for (auto &card : cards) {
        if (card.image)
            SDL_DestroyTexture(card.image);
        card = {};
    }
}
void App::readCard(int slot) {
    auto &card = cards[slot];
    card.scanned = true;
    std::error_code ec;
    auto stamp = fs::last_write_time(core.statePath(slot), ec);
    if (!ec) {
        using namespace std::chrono;
        auto t = system_clock::to_time_t(system_clock::now() +
                  duration_cast<system_clock::duration>(stamp - fs::file_time_type::clock::now()));
        std::tm local{};
#ifdef _WIN32
        if (localtime_s(&local, &t) == 0)
#else
        if (localtime_r(&t, &local))
#endif
            std::strftime(card.date, sizeof(card.date), "%Y-%m-%d %H:%M", &local);
    }
    std::vector<uint32_t> pixels;
    unsigned w = 0, h = 0;
    card.invalid = !core.slotPreview(slot, pixels, w, h);
    if (card.invalid || !w || !h)
        return;
    auto *image = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ARGB8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!image)
        return;
    SDL_SetTextureBlendMode(image, SDL_BLENDMODE_NONE);
    if (SDL_UpdateTexture(image, nullptr, pixels.data(), w * 4) == 0)
        card.image = image;
    else
        SDL_DestroyTexture(image);
}

void App::saveCards() {
    if (button("Save in first free slot", nullptr, {-1, 0}))
        saveFirstFree();
    // Invalidate between frames only. An ImGui draw command may still reference
    // a card after a save button in the same row has been clicked.
    if (cardsRevision != core.saveRevision) {
        clearSlotImages();
        cardsRevision = core.saveRevision;
        fileStatus.clear();
    }
    float font = ImGui::GetFontSize();
    float em = ImGui::GetContentRegionAvail().x / font;
    int columns = em >= 47 ? 3 : em >= 30 ? 2 : 1;
    if (!ImGui::BeginTable("##slots", columns, ImGuiTableFlags_SizingStretchSame |
                            ImGuiTableFlags_PadOuterX | ImGuiTableFlags_RowBg |
                            ImGuiTableFlags_BordersInnerV))
        return;
    bool decoded = false;
    for (int i = 1; i <= 9; ++i) {
        ImGui::TableNextColumn();
        ImGui::PushID(i);
        bool occupied = fileAvailable(core.statePath(i));
        auto &card = cards[i];
        float width = ImGui::GetContentRegionAvail().x;
        float h = std::min(width * .60f, font * 6.f);
        if (occupied && !card.scanned && !decoded &&
            ImGui::IsRectVisible({width, h + font * 3})) {
            readCard(i);
            decoded = dirty = true;
        }
        ImGui::Spacing();
        ImGui::TextColored(occupied ? ImVec4{.55f, .94f, .79f, 1} : ImGui::GetStyleColorVec4(ImGuiCol_TextDisabled),
                           "%s %d", tr("Slot"), i);
        if (occupied && *card.date && ImGui::CalcTextSize(card.date).x +
            ImGui::GetItemRectSize().x + ImGui::GetStyle().ItemSpacing.x < width) {
            ImGui::SameLine();
            ImGui::TextDisabled("%s", card.date);
        } else if (occupied && *card.date)
            ImGui::TextDisabled("%s", card.date);
        if (occupied) {
            auto pos = ImGui::GetCursorScreenPos();
            auto *d = ImGui::GetWindowDrawList();
            d->AddRectFilled(pos, pos + ImVec2(width, h), IM_COL32(7, 18, 28, 245), font * .28f);
            if (card.image) {
                float x = (width - h * 8 / 7) * .5f;
                d->AddImage((ImTextureID)(intptr_t)card.image, pos + ImVec2(x, 0), pos + ImVec2(width - x, h));
            }
            ImGui::Dummy({width, h});
            if (card.invalid)
                ImGui::TextWrapped("%s", tr("Save state integrity check failed"));
        } else
            ImGui::TextDisabled("%s", tr("Empty"));
        float required = std::max(ImGui::CalcTextSize(tr("Load")).x, ImGui::CalcTextSize(tr("Save")).x) +
                         ImGui::GetStyle().FramePadding.x * 2;
        bool pair = occupied && width >= required * 2 + ImGui::GetStyle().ItemSpacing.x;
        float half = pair ? (width - ImGui::GetStyle().ItemSpacing.x) / (2 * uiUnit()) : -1;
        if (occupied) {
            ImGui::BeginDisabled(card.invalid || !card.scanned);
            if (button("Load", nullptr, {half, 0}))
                request(2, i);
            ImGui::EndDisabled();
            if (pair)
                ImGui::SameLine();
        }
        if (button("Save", nullptr, {half, 0}))
            request(1, i);
        ImGui::Spacing();
        ImGui::PopID();
    }
    ImGui::EndTable();
}
} // namespace mcu
