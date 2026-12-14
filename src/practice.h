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
    uint64_t attempts = 0, last = 0, best = 0;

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
    bool jump(Core &core, int slot = -1) {
        if (!core.loaded || slot < -1 || slot > 9 || (slot == -1 && !marked(core)))
            return false;
        auto here = core.state(true);
        if (here.empty() || !(slot == -1 ? core.restore(anchor) : core.loadState(slot)))
            return false;
        bind(core);
        undo = std::move(here);
        undoRunning = running;
        undoClean = clean;
        running = clean = slot == -1;
        if (running)
            ++attempts;
        return true;
    }
    bool back(Core &core) {
        if (!canUndo(core) || !core.restore(undo))
            return false;
        undo = {};
        running = undoRunning;
        clean = undoClean;
        return true;
    }
    bool finish(const Core &core) {
        if (!marked(core) || !elapsed(core))
            return false;
        last = elapsed(core);
        if (clean && (!best || last < best))
            best = last;
        running = false;
        return true;
    }
};
} // namespace mcu
