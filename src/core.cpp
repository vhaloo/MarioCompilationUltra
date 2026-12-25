#include "core.h"
#include "frame_state.h"
#include <memory>
#include "performance.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <zlib.h>
#include <lz4.h>
namespace mcu {
namespace {
// Process independent blocks without assuming either snapshot is aligned.
void xorCheckpoint(uint8_t *dst, const uint8_t *src, size_t bytes) {
    size_t i = 0;
    for (; i + sizeof(uint64_t) <= bytes; i += sizeof(uint64_t)) {
        uint64_t a, b;
        std::memcpy(&a, dst + i, sizeof(a));
        std::memcpy(&b, src + i, sizeof(b));
        a ^= b;
        std::memcpy(dst + i, &a, sizeof(a));
    }
    for (; i < bytes; ++i)
        dst[i] ^= src[i];
}
} // namespace
Core *Core::active = nullptr;
bool Core::environment(unsigned cmd, void *d) {
    auto &a = *active;
    switch (cmd) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
        *(bool *)d = true;
        return true;
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
        int n = *(retro_pixel_format *)d;
        if (n > 2)
            return false;
        a.pixelFormat = n;
        return true;
    }
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
        *(const char **)d = a.systemDir.c_str();
        return true;
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
        *(const char **)d = a.saveDir.c_str();
        return true;
    case RETRO_ENVIRONMENT_GET_CORE_OPTIONS_VERSION:
        *(unsigned *)d = 0;
        return true;
    case RETRO_ENVIRONMENT_SET_VARIABLES: {
        auto *v = (retro_variable *)d;
        for (; v && v->key; v++) {
            std::string s = v->value ? v->value : "";
            auto p = s.find(';');
            if (p != std::string::npos) {
                s = s.substr(p + 1);
                while (!s.empty() && s.front() == ' ')
                    s.erase(s.begin());
                s = s.substr(0, s.find('|'));
            }
            a.options[v->key] = s;
        }
        a.options["snes9x_overscan"] = "enabled";
        a.options["snes9x_gfx_hires"] = "enabled";
        a.options["snes9x_overclock_superfx"] = "100%";
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE: {
        auto *v = (retro_variable *)d;
        auto i = a.options.find(v->key ? v->key : "");
        if (i == a.options.end()) {
            v->value = nullptr;
            return false;
        }
        v->value = i->second.c_str();
        return true;
    }
    case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE:
        *(bool *)d = false;
        return true;
    case RETRO_ENVIRONMENT_SET_SUPPORT_NO_GAME:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_MEMORY_MAPS:
    case RETRO_ENVIRONMENT_SET_GEOMETRY:
        return true;
    case RETRO_ENVIRONMENT_GET_INPUT_BITMASKS:
        return true;
    default:
        return false;
    }
}
void Core::video(const void *data, unsigned w, unsigned h, size_t pitch) {
    if (!data || w > 1024 || h > 1024)
        return;
    auto &a = *active;
    a.width = w;
    a.height = h;
    a.native.resize(size_t(w) * h);
    const auto &colors = nativeColorTable(a.pixelFormat == RETRO_PIXEL_FORMAT_RGB565);
    for (unsigned y = 0; y < h; y++) {
        auto *p = (const uint8_t *)data + y * pitch;
        for (unsigned x = 0; x < w; x++) {
            uint32_t c;
            if (a.pixelFormat == RETRO_PIXEL_FORMAT_XRGB8888)
                c = ((const uint32_t *)p)[x] | 0xff000000;
            else {
                c = colors[((const uint16_t *)p)[x]];
            }
            a.native[y * w + x] = c;
        }
    }
    mcuObserve(a.snapshot, true);
    ++a.imageVersion;
}
size_t Core::audio(const int16_t *d, size_t n) {
    auto &a = *active;
    a.audioFrames += n;
    if (a.recordingAudio && n)
        a.frameAudio.insert(a.frameAudio.end(), d, d + n * 2);
    if (!a.device || a.headless || a.settings.mute || !n)
        return n;
    if (SDL_GetQueuedAudioSize(a.device) > uint32_t(a.sampleRate) * 4 / 8)
        return n;
    auto &b = a.audioScratch;
    b.resize(n * 2);
    for (size_t i = 0; i < n * 2; i++)
        b[i] = int16_t(int(d[i]) * a.settings.volume / 100);
    SDL_QueueAudio(a.device, b.data(), uint32_t(b.size() * 2));
    return n;
}
void Core::sample(int16_t l, int16_t r) {
    int16_t d[2]{l, r};
    audio(d, 1);
}
int16_t Core::input(unsigned port, unsigned device, unsigned, unsigned id) {
    if (port > 1 || device != RETRO_DEVICE_JOYPAD)
        return 0;
    if (id == RETRO_DEVICE_ID_JOYPAD_MASK)
        return int16_t(active->buttons[port]);
    return id < 16 ? ((active->buttons[port] >> id) & 1) : 0;
}
Core::~Core() {
    unload();
    if (initialised)
        retro_deinit();
    if (device)
        SDL_CloseAudioDevice(device);
    if (active == this)
        active = nullptr;
}
bool Core::load(const fs::path &p, const std::string &id, bool resume) {
    try {
        if (executionBlocked) {
            status = "Cartridge execution disabled for this preview";
            return false;
        }
        auto c = readRom(p);
        if (!offers(c.family, id))
            throw std::runtime_error("Cartridge does not contain this game");
        if (!loadBytes(std::move(c), id))
            return false;
        readSram();
        if (resume && settings.autoResume) {
            if (fs::exists(statePath(0)))
                resumed = loadState(0);
            if (!resumed && fs::exists(statePath(0, true)))
                recovered = resumed = loadState(0, true);
        }
        return true;
    } catch (const std::exception &e) {
        status = e.what();
        return false;
    }
}
bool Core::loadBytes(Cartridge c, const std::string &id) {
    if (executionBlocked) {
        status = "Cartridge execution disabled for this preview";
        return false;
    }
    unload();
    if (active && active != this) {
        status = "A SNES core is already running";
        return false;
    }
    active = this;
    cart = std::move(c);
    currentId = id;
    if (!initialised) {
        systemDir = (settings.dataDir / "system").u8string();
        saveDir = (settings.dataDir / "saves").u8string();
        fs::create_directories(fs::u8path(saveDir));
        retro_set_environment(environment);
        retro_set_video_refresh(video);
        retro_set_audio_sample(sample);
        retro_set_audio_sample_batch(audio);
        retro_set_input_poll([] {});
        retro_set_input_state(input);
        retro_init();
        initialised = true;
    }
    retro_game_info info{};
    info.data = cart.bytes.data();
    info.size = cart.bytes.size();
    // The pinned libretro loader probes both 0x7fc0 and 0xffc0 for BS-X headers,
    // even for a 32 KiB cartridge. Supply readable padding for that sniff without
    // changing the actual ROM size, bytes, checksum or engine mapping.
    std::vector<uint8_t> guarded;
    if (cart.bytes.size() < 0x10000) {
        guarded = cart.bytes;
        guarded.resize(0x10000, 0);
        info.data = guarded.data();
    }
    if (!retro_load_game(&info)) {
        status = "SNES engine refused the cartridge";
        return false;
    }
    loaded = true;
    recovered = resumed = false;
    ++saveRevision;
    frame = 0;
    // Texture/scene caches use this version across cartridge changes too.
    ++imageVersion;
    audioFrames = 0;
    width = 256;
    height = 224;
    native.assign(256 * 224, 0xff000000);
    // Observer data belongs to the previous rendered cartridge until a fresh
    // video callback arrives. Keep it invalid during this new boot, and avoid a
    // large temporary snapshot on Windows' small default thread stack.
    snapshot.ram.fill(0);
    snapshot.sram.fill(0);
    snapshot.vram.fill(0);
    snapshot.palette.fill(0);
    for (auto &layer : snapshot.layers)
        layer = {};
    snapshot.mode = snapshot.brightness = snapshot.mainLayers = 0;
    snapshot.blank = 1;
    snapshot.rasterValid = false;
    retro_system_av_info av{};
    retro_get_system_av_info(&av);
    fps = av.timing.fps;
    sampleRate = av.timing.sample_rate;
    retro_set_controller_port_device(0, RETRO_DEVICE_JOYPAD);
    retro_set_controller_port_device(1, RETRO_DEVICE_JOYPAD);
    // The pinned core measures its fixed cartridge layout by running a whole
    // serialization pass. The size stays valid until the next cartridge load.
    engineStateBytes = retro_serialize_size();
    if (device) {
        SDL_CloseAudioDevice(device);
        device = 0;
    }
    if (!headless) {
        SDL_AudioSpec spec{};
        spec.freq = int(std::lround(sampleRate));
        spec.format = AUDIO_S16SYS;
        spec.channels = 2;
        spec.samples = 1024;
        device = SDL_OpenAudioDevice(nullptr, 0, &spec, nullptr, 0);
        if (device)
            SDL_PauseAudioDevice(device, 0);
    }
    status = "Cartridge loaded";
    return true;
}
void Core::saveSram() {
    if (!loaded)
        return;
    size_t n = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    auto *p = (uint8_t *)retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (p && n)
        atomicWrite(settings.dataDir / "saves" / (hex32(cart.checksum) + ".srm"), {p, p + n});
}
void Core::readSram() {
    auto f = settings.dataDir / "saves" / (hex32(cart.checksum) + ".srm");
    if (!fs::exists(f))
        return;
    auto b = readFile(f);
    size_t n = retro_get_memory_size(RETRO_MEMORY_SAVE_RAM);
    void *p = retro_get_memory_data(RETRO_MEMORY_SAVE_RAM);
    if (p && n == b.size())
        std::memcpy(p, b.data(), n);
}
void Core::unload() {
    if (!loaded)
        return;
    try {
        if (settings.autoResume)
            save(0);
        saveSram();
    } catch (const std::exception &e) {
        status = e.what();
    }
    retro_unload_game();
    loaded = false;
    clearHistory();
    buttons[0] = buttons[1] = 0;
    clearAudio();
}
void Core::tick() {
    if (!loaded)
        return;
    if (reverseDirection) {
        clearAudio();
        reverseDirection = false;
    }
    unsigned previousWidth = width, previousHeight = height;
    bool captured = settings.rewind && captureRaw(engineStateBytes);
    frameAudio.clear();
    recordingAudio = captured && settings.rewindAudio && !settings.mute && (device || headless);
    retro_run();
    recordingAudio = false;
    ++frame;
    mcuObserveMemory(snapshot);
    if (captured)
        appendHistory(previousWidth, previousHeight);
    else if (!history.empty())
        clearHistory();
    if (frame % 1800 == 0) {
        try {
            saveSram();
        } catch (const std::exception &e) {
            status = e.what();
        }
    }
}
void Core::reset() {
    if (loaded) {
        retro_reset();
        frame = 0;
        clearHistory();
        clearAudio();
    }
}
void Core::clearAudio() {
    if (device)
        SDL_ClearQueuedAudio(device);
}
bool Core::captureRaw(size_t engineSize) const {
    if (!engineSize)
        return false;
    auto &raw = stateScratch;
    size_t presentationOffset = engineSize + native.size() * sizeof(uint32_t);
    raw.resize(presentationOffset + PresentationBytes);
    if (!retro_serialize(raw.data(), engineSize))
        return false;
    std::memcpy(raw.data() + engineSize, native.data(), native.size() * sizeof(uint32_t));
    writePresentation(raw.data() + presentationOffset, snapshot, frame);
    return true;
}
void Core::clearHistory() {
    history.clear();
    historyBytes = 0;
    std::vector<uint8_t>().swap(rewindHead);
}
void Core::appendHistory(unsigned w, unsigned h) {
    RewindFrame entry{{}, {}, w, h, stateScratch.size()};
    if (!history.empty()) {
        // The newest checkpoint is always directly playable. Each entry carries
        // only what is needed to reconstruct its predecessor, so evicting the
        // oldest entry never invalidates the rest of the chain.
        if (rewindHead.size() == stateScratch.size())
            xorCheckpoint(rewindHead.data(), stateScratch.data(), rewindHead.size());
        // A resolution change can change the length. In that case the previous
        // raw checkpoint is stored in full and both dimensions travel with it.
        int limit = LZ4_compressBound(int(rewindHead.size()));
        packedScratch.resize(limit);
        int used = LZ4_compress_fast(reinterpret_cast<const char *>(rewindHead.data()),
                                     reinterpret_cast<char *>(packedScratch.data()),
                                     int(rewindHead.size()), limit, 3);
        if (used > 0)
            entry.previous.assign(packedScratch.begin(), packedScratch.begin() + used);
        else
            clearHistory();
    }
    rewindHead.swap(stateScratch);
    entry.pcm.swap(frameAudio);
    historyBytes += entry.bytes();
    history.push_back(std::move(entry));
    const size_t budgets[]{24, 96, 192};
    size_t budget = budgets[std::clamp(settings.rewindMemory, 0, 2)] * 1024 * 1024;
    while (!history.empty() && (history.size() > size_t(fps * 120) || rewindBytes() > budget)) {
        historyBytes -= history.front().bytes();
        history.pop_front();
    }
    if (history.empty())
        clearHistory();
}
std::vector<uint8_t> Core::state(bool fastRewind) const {
    if (!loaded)
        return {};
    size_t engineSize = engineStateBytes;
    if (!captureRaw(engineSize))
        return {};
    const auto &raw = stateScratch;
    uLongf packedSize =
        fastRewind ? LZ4_compressBound(int(raw.size())) : compressBound(uLong(raw.size()));
    auto &b = packedScratch;
    b.resize(32 + packedSize);
    std::memcpy(b.data(), fastRewind ? "MCUFRM4" : "MCUFRM3", 8);
    auto put = [&](size_t p, uint32_t v) {
        for (int i = 0; i < 4; i++)
            b[p + i] = uint8_t(v >> (i * 8));
    };
    put(8, uint32_t(engineSize));
    put(12, uint32_t(native.size()));
    put(16, width);
    put(20, height);
    put(24, uint32_t(raw.size()));
    put(28, crc(raw));
    if (fastRewind) {
        int size = LZ4_compress_default(reinterpret_cast<const char *>(raw.data()),
                                        reinterpret_cast<char *>(b.data() + 32), int(raw.size()),
                                        int(packedSize));
        if (size <= 0)
            return {};
        packedSize = size;
    } else if (compress2(b.data() + 32, &packedSize, raw.data(), uLong(raw.size()), Z_BEST_SPEED) !=
               Z_OK)
        return {};
    // Return an independent save while retaining the compression buffer for reuse.
    return std::vector<uint8_t>(b.begin(), b.begin() + 32 + packedSize);
}
bool Core::decodeState(const std::vector<uint8_t> &b, std::vector<uint8_t> &raw) const {
    if (!loaded || b.size() < 32 || b.size() > 4 * 1024 * 1024)
        return false;
    bool current = !std::memcmp(b.data(), "MCUFRM3", 8) || !std::memcmp(b.data(), "MCUFRM4", 8);
    bool fastRewind = !std::memcmp(b.data(), "MCUFRM2", 8) || !std::memcmp(b.data(), "MCUFRM4", 8);
    if (!current && !fastRewind && std::memcmp(b.data(), "MCUFRM1", 8))
        return false;
    size_t engineSize = u32(b, 8), count = u32(b, 12), w = u32(b, 16), h = u32(b, 20),
           bytes = u32(b, 24);
    if (!engineStateBytes || engineSize != engineStateBytes || w > 1024 || h > 1024 ||
        count != w * h || !w || !h ||
        bytes != engineSize + count * 4 + (current ? PresentationBytes : 0) || bytes > 4 * 1024 * 1024)
        return false;
    raw.resize(bytes);
    uLongf size = uLongf(bytes);
    if (fastRewind) {
        int decoded = LZ4_decompress_safe(reinterpret_cast<const char *>(b.data() + 32),
                                          reinterpret_cast<char *>(raw.data()), int(b.size() - 32),
                                          int(bytes));
        if (decoded != int(bytes))
            return false;
    } else if (uncompress(raw.data(), &size, b.data() + 32, uLong(b.size() - 32)) != Z_OK ||
               size != bytes)
        return false;
    return crc(raw) == u32(b, 28);
}
bool Core::restore(const std::vector<uint8_t> &b, bool flushAudio) {
    if (!decodeState(b, stateScratch))
        return false;
    const bool current = b[6] == '3' || b[6] == '4';
    if (!restoreRaw(stateScratch, engineStateBytes, u32(b, 16), u32(b, 20), current, flushAudio))
        return false;
    clearHistory();
    return true;
}
bool Core::restoreRaw(const std::vector<uint8_t> &raw, size_t engineSize, unsigned w, unsigned h,
                      bool hasPresentation, bool flushAudio) {
    size_t count = size_t(w) * h;
    if (raw.size() != engineSize + count * sizeof(uint32_t) + (hasPresentation ? PresentationBytes : 0))
        return false;
    uint64_t restoredFrame = frame;
    if (hasPresentation) {
        if (!restoreDisplay)
            restoreDisplay = std::make_unique<McuPresentation>();
        if (!readPresentation(raw.data() + engineSize + count * 4, PresentationBytes, *restoreDisplay,
                              restoredFrame))
            return false;
    }
    if (!retro_unserialize(raw.data(), engineSize))
        return false;
    width = unsigned(w);
    height = unsigned(h);
    native.resize(count);
    std::memcpy(native.data(), raw.data() + engineSize, count * 4);
    if (flushAudio)
        clearAudio();
    if (hasPresentation) {
        static_cast<McuPresentation &>(snapshot) = *restoreDisplay;
        mcuObserveMemory(snapshot);
        frame = restoredFrame;
    } else
        mcuObserve(snapshot);
    lastRestoreImage = ++imageVersion;
    return true;
}
fs::path Core::statePath(int n, bool previous) const {
    return settings.dataDir / "states" /
           (hex32(cart.checksum) + "_" + currentId + "_" + std::to_string(n) +
            (previous ? ".previous.mstate" : ".mstate"));
}
// Validate the display payload as well as both checksums, without touching the
// running machine. A corrupt current file must never displace a usable backup.
bool Core::inspectState(const std::vector<uint8_t> &blob, std::vector<uint8_t> &raw) const {
    if (!decodeState(blob, raw))
        return false;
    if (blob[6] != '3' && blob[6] != '4')
        return true;
    auto display = std::make_unique<McuPresentation>();
    uint64_t frameNumber = 0;
    return readPresentation(raw.data() + raw.size() - PresentationBytes, PresentationBytes,
                            *display, frameNumber);
}
void Core::retainPrevious(int n, const std::vector<uint8_t> &next) {
    auto current = statePath(n);
    if (!fs::exists(current))
        return;
    const auto stamp = fs::last_write_time(current);
    if (fs::file_size(current) > 4 * 1024 * 1024)
        return;
    auto existing = readFile(current, 4 * 1024 * 1024);
    if (existing == next)
        return;
    std::vector<uint8_t> raw;
    try {
        if (!inspectState(unpackSlot(existing), raw))
            return;
    } catch (const std::runtime_error &) {
        return;
    }
    auto previous = statePath(n, true);
    atomicWrite(previous, existing);
    std::error_code ignored;
    fs::last_write_time(previous, stamp, ignored);
}
bool Core::save(int n) {
    try {
        if (!loaded || n < 0 || n > 9)
            return false;
        auto b = state();
        if (b.empty())
            throw std::runtime_error("Cannot capture a save state");
        std::vector<uint8_t> out(32);
        std::memcpy(out.data(), "MCU-SNES-STATE1", 15);
        auto put = [&](size_t p, uint32_t v) {
            for (int i = 0; i < 4; i++)
                out[p + i] = uint8_t(v >> (i * 8));
        };
        put(16, cart.checksum);
        put(20, uint32_t(b.size()));
        put(24, crc(b));
        put(28, 0x1bcc369e);
        out.insert(out.end(), b.begin(), b.end());
        retainPrevious(n, out);
        atomicWrite(statePath(n), out);
        ++saveRevision;
        status = n ? "State saved" : "Automatic resume saved";
        return true;
    } catch (const std::exception &e) {
        status = e.what();
        return false;
    }
}
std::vector<uint8_t> Core::readSlot(int n, bool previous) const {
    if (!loaded || n < 0 || n > 9)
        throw std::runtime_error("Save slot is empty");
    return unpackSlot(readFile(statePath(n, previous), 4 * 1024 * 1024));
}
std::vector<uint8_t> Core::unpackSlot(std::vector<uint8_t> b) const {
    if (b.size() < 32 || std::memcmp(b.data(), "MCU-SNES-STATE1", 15) ||
        u32(b, 16) != cart.checksum || u32(b, 20) != b.size() - 32 || u32(b, 28) != 0x1bcc369e)
        throw std::runtime_error("Save state belongs to a different cartridge or engine");
    auto expected = u32(b, 24);
    b.erase(b.begin(), b.begin() + 32);
    if (crc(b) != expected)
        throw std::runtime_error("Save state integrity check failed");
    return b;
}
bool Core::slotPreview(int n, std::vector<uint32_t> &pixels, unsigned &w, unsigned &h,
                       bool previous) const {
    // Never call retro_unserialize when browsing: even a temporary restore
    // would disturb the sound queue, rewind chain and cartridge SRAM.
    pixels.clear();
    w = h = 0;
    try {
        auto b = readSlot(n, previous);
        std::vector<uint8_t> raw;
        if (!inspectState(b, raw))
            return false;
        auto width = u32(b, 16), height = u32(b, 20);
        unsigned stride = std::max(1u, (std::max(width, height) + 127) / 128);
        w = (width + stride - 1) / stride;
        h = (height + stride - 1) / stride;
        pixels.resize(size_t(w) * h);
        for (unsigned y = 0; y < h; ++y)
            for (unsigned x = 0; x < w; ++x) {
                size_t index = (size_t(y) * width + x) * stride;
                std::memcpy(&pixels[size_t(y) * w + x], raw.data() + engineStateBytes + index * 4, 4);
            }
        return true;
    } catch (const std::exception &) {
        pixels.clear();
        w = h = 0;
        return false;
    }
}
bool Core::loadState(int n, bool previous) {
    try {
        if (!loaded || n < 0 || n > 9 || !fs::exists(statePath(n, previous))) {
            status = "Save slot is empty";
            return false;
        }
        auto blob = readSlot(n, previous);
        if (!restore(blob))
            throw std::runtime_error("Save state integrity check failed");
        status = "State restored";
        return true;
    } catch (const std::exception &e) {
        status = e.what();
        return false;
    }
}
std::vector<int16_t> Core::reverseStereo(const std::vector<int16_t> &samples) {
    std::vector<int16_t> out(samples.size());
    size_t count = samples.size() / 2;
    for (size_t i = 0; i < count; ++i) {
        out[i * 2] = samples[(count - i - 1) * 2];
        out[i * 2 + 1] = samples[(count - i - 1) * 2 + 1];
    }
    if (samples.size() & 1)
        out.back() = samples.back();
    return out;
}
bool Core::rewind() {
    if (!reverseDirection) {
        clearAudio();
        reverseDirection = true;
    }
    if (history.empty())
        return false;
    const auto &latest = history.back();
    if (!restoreRaw(rewindHead, engineStateBytes, latest.width, latest.height, true, false)) {
        clearHistory();
        return false;
    }
    auto entry = std::move(history.back());
    history.pop_back();
    historyBytes -= entry.bytes();
    if (history.empty()) {
        clearHistory();
    } else {
        stateScratch.resize(history.back().rawBytes);
        int size = LZ4_decompress_safe(reinterpret_cast<const char *>(entry.previous.data()),
                                       reinterpret_cast<char *>(stateScratch.data()),
                                       int(entry.previous.size()), int(stateScratch.size()));
        if (size == int(stateScratch.size())) {
            if (rewindHead.size() == stateScratch.size())
                xorCheckpoint(stateScratch.data(), rewindHead.data(), stateScratch.size());
            rewindHead.swap(stateScratch);
        } else
            clearHistory();
    }
    if (device && !headless && !settings.mute && settings.rewindAudio && !entry.pcm.empty()) {
        // This entry has left the history. Its PCM can be reversed in place.
        auto &reversed = entry.pcm;
        for (size_t i = 0, frames = reversed.size() / 2; i < frames / 2; ++i) {
            size_t other = (frames - i - 1) * 2;
            std::swap(reversed[i * 2], reversed[other]);
            std::swap(reversed[i * 2 + 1], reversed[other + 1]);
        }
        for (auto &sample : reversed)
            sample = int16_t(int(sample) * settings.volume / 100);
        SDL_QueueAudio(device, reversed.data(), Uint32(reversed.size() * sizeof(int16_t)));
    }
    return true;
}

} // namespace mcu
