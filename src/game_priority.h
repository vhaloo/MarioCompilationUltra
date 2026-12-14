#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

namespace mcu {
struct WindowsScheduler {
    static constexpr DWORD normal = NORMAL_PRIORITY_CLASS;
    static constexpr DWORD foreground = ABOVE_NORMAL_PRIORITY_CLASS;
    DWORD current() const { return GetPriorityClass(GetCurrentProcess()); }
    bool set(DWORD level) const { return SetPriorityClass(GetCurrentProcess(), level) != 0; }
};

// A crowded CPU can delay the emulator and the render submission thread even
// at minimum resolution. Only adjust a normal-class process, on play transitions.
// Never replace a user's custom class, modify another process or persist the change.
template <typename Scheduler = WindowsScheduler> class GamePriority {
    Scheduler scheduler;
    bool requested = false;
    bool changed = false;

  public:
    explicit GamePriority(Scheduler s = {}) : scheduler(s) {}
    GamePriority(const GamePriority &) = delete;
    GamePriority &operator=(const GamePriority &) = delete;
    ~GamePriority() { update(false); }
    void update(bool playing) {
        if (requested == playing)
            return;
        requested = playing;
        if (playing) {
            changed = scheduler.current() == Scheduler::normal && scheduler.set(Scheduler::foreground);
        } else if (changed) {
            if (scheduler.current() == Scheduler::foreground)
                scheduler.set(Scheduler::normal);
            changed = false;
        }
    }
};
} // namespace mcu
#endif
