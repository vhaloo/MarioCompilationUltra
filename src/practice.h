#pragma once
#include "core.h"

namespace mcu {
// Both snapshots are session-local. Never borrow the auto-resume or numbered slots.
class Practice {
    std::vector<uint8_t> anchor, undo;
    std::string game;
    uint32_t checksum = 0;
    uint64_t origin = 0;
    bool undoRunning = false, undoClean = false;
    void keepUndo(const Core &core, std::vector<uint8_t> here) {
        bind(core);
        undo = std::move(here);
        undoRunning = running;
        undoClean = clean;
    }
    bool matches(const Core &core) const {
        return core.loaded && game == core.currentId && checksum == core.cart.checksum;
    }
    void bind(const Core &core) {
        if (!matches(core)) {
            *this = {};
            game = core.currentId;
            checksum = core.cart.checksum;
        }
    }

  public:
    bool running = false, clean = false;
    uint64_t attempts = 0, last = 0, best = 0, loopFrames = 0;
    // Capture only at the leading edge. Holding rewind never serializes another undo.
    bool rewind(Core &core, bool first) {
        if (!core.loaded || !core.rewindCount())
            return false;
        auto here = first ? core.state(true) : std::vector<uint8_t>{};
        if (!core.rewind())
            return false;
        if (!here.empty())
            keepUndo(core, std::move(here));
        clean = false;
        loopFrames = 0;
        return true;
    }

    bool marked(const Core &core) const { return matches(core) && !anchor.empty(); }
    bool canUndo(const Core &core) const { return matches(core) && !undo.empty(); }
    uint64_t elapsed(const Core &core) const {
        return running && core.frame >= origin ? core.frame - origin : 0;
    }
    bool mark(const Core &core) {
        if (!core.loaded)
            return false;
        auto here = core.state(true);
        if (here.empty())
            return false;
        *this = {};
        bind(core);
        anchor = std::move(here);
        origin = core.frame;
        attempts = 1;
        running = clean = true;
        return true;
    }
    bool jump(Core &core, int slot = -1, bool previous = false) {
        if (!core.loaded || slot < -1 || slot > 9 || (slot == -1 && !marked(core)))
            return false;
        auto here = core.state(true);
        if (here.empty() || !(slot == -1 ? core.restore(anchor) : core.loadState(slot, previous)))
            return false;
        keepUndo(core, std::move(here));
        loopFrames = 0;
        running = clean = slot == -1;
        if (running)
            ++attempts;
        return true;
    }
    // The end point is a duration in emulated frames, independent of refresh rate.
    // Only the user's original jump owns the undo point across automatic repeats.
    bool startLoop(Core &core) {
        const auto length = elapsed(core);
        if (!length || length < core.fps * .5 || !jump(core))
            return false;
        loopFrames = length;
        return true;
    }
    bool repeatIfDue(Core &core) {
        if (!loopFrames || elapsed(core) < loopFrames)
            return false;
        if (!marked(core) || !core.restore(anchor)) {
            loopFrames = 0;
            running = clean = false;
            return false;
        }
        ++attempts;
        clean = true;
        return true;
    }
    bool back(Core &core) {
        if (!canUndo(core) || !core.restore(undo))
            return false;
        loopFrames = 0;
        undo = {};
        running = undoRunning;
        clean = undoClean;
        return true;
    }
    bool finish(const Core &core) {
        if (!marked(core) || !elapsed(core))
            return false;
        loopFrames = 0;
        last = elapsed(core);
        if (clean && (!best || last < best))
            best = last;
        running = false;
        return true;
    }
};
} // namespace mcu
