#pragma once
#include "observer.h"
#include "settings.h"
#include <SDL.h>
#include <deque>
#include <libretro.h>
#include <map>
#include <memory>
namespace mcu {
class Core {
    static Core *active;
    static bool environment(unsigned, void *);
    static void video(const void *, unsigned, unsigned, size_t);
    static size_t audio(const int16_t *, size_t);
    static int16_t input(unsigned, unsigned, unsigned, unsigned);
    static void sample(int16_t, int16_t);
    std::map<std::string, std::string> options;
    std::string systemDir, saveDir;
    bool initialised = false;
    int pixelFormat = RETRO_PIXEL_FORMAT_0RGB1555;
    struct RewindFrame {
        std::vector<uint8_t> previous;
        std::vector<int16_t> pcm;
        unsigned width, height;
        size_t rawBytes;
        size_t bytes() const {
            return sizeof(*this) + previous.capacity() + pcm.capacity() * sizeof(int16_t);
        }
    };
    std::deque<RewindFrame> history;
    std::vector<uint8_t> rewindHead;
    size_t historyBytes = 0;
    size_t engineStateBytes = 0;
    std::vector<int16_t> frameAudio, audioScratch;
    mutable std::vector<uint8_t> stateScratch, packedScratch;
    bool recordingAudio = false, reverseDirection = false;
    std::unique_ptr<McuPresentation> restoreDisplay;
    bool captureRaw(size_t engineSize) const;
    bool decodeState(const std::vector<uint8_t> &, std::vector<uint8_t> &) const;
    std::vector<uint8_t> readSlot(int, bool previous = false) const;
    std::vector<uint8_t> unpackSlot(std::vector<uint8_t>) const;
    bool inspectState(const std::vector<uint8_t> &, std::vector<uint8_t> &) const;
    void retainPrevious(int, const std::vector<uint8_t> &);
    bool restoreRaw(const std::vector<uint8_t> &, size_t engineSize, unsigned w, unsigned h,
                    bool hasPresentation, bool flushAudio);
    void appendHistory(unsigned w, unsigned h);
    void clearHistory();
    void saveSram();
    void readSram();

  public:
    void flushBattery() {
        if (loaded)
            saveSram();
    }
    Settings &settings;
    Cartridge cart;
    McuVideo snapshot;
    std::vector<uint32_t> native;
    unsigned width = 256, height = 224;
    uint16_t buttons[2]{};
    bool loaded = false, headless = false, executionBlocked = false;
    std::string currentId, status;
    uint64_t frame = 0, imageVersion = 0, lastRestoreImage = 0, audioFrames = 0;
    double fps = 60.0988138974405, sampleRate = 32040;
    SDL_AudioDeviceID device = 0;
    explicit Core(Settings &s) : settings(s) {}
    ~Core();
    bool load(const fs::path &, const std::string &, bool resume = true);
    bool loadBytes(Cartridge, const std::string &);
    void unload();
    void tick();
    void reset();
    void clearAudio();
    std::vector<uint8_t> state(bool fastRewind = false) const;
    bool restore(const std::vector<uint8_t> &, bool flushAudio = true);
    // This revision is independent of the emulated frame counter, which rewinds.
    uint64_t saveRevision = 0;
    bool resumed = false, recovered = false;
    bool slotPreview(int, std::vector<uint32_t> &, unsigned &, unsigned &, bool previous = false) const;
    bool save(int);
    bool loadState(int, bool previous = false);
    bool rewind();
    fs::path statePath(int, bool previous = false) const;
    size_t rewindCount() const { return history.size(); }
    size_t rewindBytes() const { return historyBytes + rewindHead.capacity(); }
    static std::vector<int16_t> reverseStereo(const std::vector<int16_t> &);
};
} // namespace mcu
