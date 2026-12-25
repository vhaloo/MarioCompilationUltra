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

void App::syncAfterRestore(bool keepInput) {
    world.reset();
    volumeScene.clear();
    lastCompose = ~uint64_t(0);
    bootstrap = false;
    rewinding = false;
    if (!keepInput) {
        releaseInput = true;
        touch.clear();
        volumeFinger.reset();
        pendingTouchButtons = 0;
        core.buttons[0] = core.buttons[1] = 0;
    }
    dirty = true;
}

void App::sessionAction(const std::string &action, int slot) {
    if (!core.loaded)
        return;
    if (action == "clear") {
        practice = {};
        return;
    }
    if (action == "load" || action == "previous") {
        if (slot < 0 || slot > 9 || !practice.jump(core, slot, action == "previous")) {
            notify(tr("Save operation failed."));
            return;
        }
        syncAfterRestore();
        return;
    }
    if (action == "loop" && practice.loopFrames) {
        practice.loopFrames = 0;
        notify(tr("Loop off"));
        return;
    }
    if (action == "loop" && practice.elapsed(core) < core.fps * .5) {
        notify(tr("Play at least half a second from the start point."));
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
              : action == "loop" ? practice.startLoop(core)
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
    if (practice.loopFrames && !watchActive())
        text += " / " + duration(practice.loopFrames, core.fps);
    float font = ImGui::GetFontSize();
    auto size = ImGui::CalcTextSize(text.c_str());
    auto screen = ImGui::GetIO().DisplaySize;
    ImVec2 at{(screen.x - size.x) * .5f, watchActive() ? screen.y * .68f : font * .8f};
    auto *d = ImGui::GetForegroundDrawList();
    d->AddRectFilled(at - ImVec2{font * .6f, font * .25f},
                     at + size + ImVec2{font * .6f, font * .25f}, IM_COL32(8, 21, 32, 220), font * .5f);
    if (practice.loopFrames) {
        float fraction = std::min(1.f, float(practice.elapsed(core)) / practice.loopFrames);
        auto start = at + ImVec2{0, size.y + font * .10f};
        d->AddLine(start, start + ImVec2{size.x, 0}, IM_COL32(64, 85, 96, 255), 2);
        d->AddLine(start, start + ImVec2{size.x * fraction, 0}, IM_COL32(96, 239, 207, 255), 2);
    }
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
            auto now = duration(practice.running ? practice.elapsed(core) : practice.last, core.fps);
            if (wide && ImGui::BeginTable("##times", 3, ImGuiTableFlags_SizingStretchSame)) {
                const char *labels[] = {tr("Practice"), tr("Last time"), tr("Best time")};
                const std::string values[] = {"#" + std::to_string(practice.attempts) + "    " + now,
                                              duration(practice.last, core.fps),
                                              duration(practice.best, core.fps)};
                for (int i = 0; i < 3; ++i) {
                    ImGui::TableNextColumn();
                    ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg,
                                           i == 0 ? IM_COL32(28, 63, 66, 220) : IM_COL32(33, 48, 66, 200));
                    ImGui::TextDisabled("%s", labels[i]);
                    ImGui::TextColored(i == 2 ? ImVec4{1, .84f, .51f, 1} : ImVec4{.63f, .98f, .85f, 1},
                                       "%s", values[i].c_str());
                }
                ImGui::EndTable();
            } else {
                ImGui::TextColored({.52f, .94f, .76f, 1}, "#%llu   %s",
                                   (unsigned long long)practice.attempts, now.c_str());
                if (practice.last)
                    ImGui::TextWrapped("%s  %s   ·   %s  %s", tr("Last time"),
                                       duration(practice.last, core.fps).c_str(), tr("Best time"),
                                       duration(practice.best, core.fps).c_str());
            }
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
        if (marked && practice.running) {
            ImGui::BeginDisabled(!practice.loopFrames && practice.elapsed(core) < core.fps * .5);
            if (button(practice.loopFrames ? "Stop looping" : "Loop this section", nullptr, {-1, 0}))
                sessionAction("loop");
            ImGui::EndDisabled();
            if (practice.loopFrames)
                ImGui::TextWrapped("%s   %s", tr("Loop this section"),
                                   duration(practice.loopFrames, core.fps).c_str());
        }
        if (marked && button("End practice", nullptr, {-1, 0}))
            sessionAction("clear");
        if (settings.advancedOptions && !watchActive() && settings.quickControls)
            ImGui::TextWrapped("R3 + LB   %s      R3 + RB   %s", tr("Set a start point"), tr("Try again"));
        if (settings.advancedOptions && !mobileActive() && wide) {
            ImGui::TextWrapped("Ctrl+P  %s     Ctrl+R  %s     Ctrl+T  %s",
                               tr("Set a start point"), tr("Try again"), tr("Stop timer"));
            ImGui::TextWrapped("Ctrl+L  %s     Ctrl+Z  %s",
                               tr("Loop this section"), tr("Undo load, retry or rewind"));
        }
    }
    if (practice.canUndo(core) && button("Undo load, retry or rewind", nullptr, {-1, 0}))
        sessionAction("undo");
    ImGui::Separator();
}

void App::saveSlot(int slot) {
    fileStatus.clear();
    if (core.save(slot))
        notify(std::string(tr("State saved")) + "   ·   " + tr("Slot") + " " + std::to_string(slot));
    else
        notify(tr("Save operation failed."));
}

void App::saveFirstFree() {
    if (!core.loaded)
        return;
    for (int i = 1; i <= 9; ++i) {
        std::error_code ec;
        bool exists = fs::exists(core.statePath(i), ec);
        if (ec || exists)
            continue;
        saveSlot(i);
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
    auto stamp = fs::last_write_time(core.statePath(slot, previousSlots), ec);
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
    card.invalid = !core.slotPreview(slot, pixels, w, h, previousSlots);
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
    ImGui::Checkbox(tr("Previous saves"), &previousSlots);
    if (previousSlots)
        ImGui::TextWrapped("%s", tr("One backup per slot. Loading keeps both copies."));
    if (!previousSlots && button("Save in first free slot", nullptr, {-1, 0}))
        saveFirstFree();
    // Invalidate between frames only. An ImGui draw command may still reference
    // a card after a save button in the same row has been clicked.
    if (cardsRevision != core.saveRevision || previousSlots != previousCards) {
        previousCards = previousSlots;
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
    bool decoded = false, any = false;
    for (int i = previousSlots ? 0 : 1; i <= 9; ++i) {
        bool occupied = fileAvailable(core.statePath(i, previousSlots));
        if (previousSlots && !occupied)
            continue;
        ImGui::TableNextColumn();
        any = true;
        ImGui::PushID(i);
        auto &card = cards[i];
        float width = ImGui::GetContentRegionAvail().x;
        float h = std::min(width * .60f, font * 6.f);
        if (occupied && !card.scanned && !decoded &&
            ImGui::IsRectVisible({width, h + font * 3})) {
            readCard(i);
            decoded = dirty = true;
        }
        ImGui::Spacing();
        if (!i)
            ImGui::TextWrapped("%s", tr("Automatic resume"));
        else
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
        bool pair = !previousSlots && occupied && width >= required * 2 + ImGui::GetStyle().ItemSpacing.x;
        float half = pair ? (width - ImGui::GetStyle().ItemSpacing.x) / (2 * uiUnit()) : -1;
        if (occupied) {
            ImGui::BeginDisabled(card.invalid || !card.scanned);
            if (button("Load", nullptr, {half, 0}))
                request(previousSlots ? 9 : 2, i);
            ImGui::EndDisabled();
            if (pair)
                ImGui::SameLine();
        }
        if (!previousSlots && button("Save", nullptr, {half, 0}))
            request(1, i);
        ImGui::Spacing();
        ImGui::PopID();
    }
    ImGui::EndTable();
    if (!any)
        ImGui::TextDisabled("%s", tr("Empty"));
}
} // namespace mcu
