#include "app.h"
#include <memory>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <map>
#include <sstream>
#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#include <shellapi.h>
#include "game_priority.h"
#endif
using namespace mcu;
int run(const std::vector<std::string> &args, fs::path &restart,
        std::vector<std::string> &forward) {
    Options o;
    fs::path data;
    for (size_t i = 1; i < args.size(); i++) {
        auto a = args[i];
        auto value = [&]() {
            if (++i == args.size())
                throw std::runtime_error("Missing value for " + a);
            return args[i];
        };
        if (a == "--version") {
            std::cout << "Mario Compilation Ultra " << MCU_VERSION << '\n';
            return 0;
        }
        if (a == "--help") {
            std::cout
                << "Mario Compilation Ultra " << MCU_VERSION
                << "\n--version --import FILE_OR_FOLDER --game "
                   "smb1|smb2|smb3|world|yoshi|lostlevels\n--data-dir FOLDER --size WIDTHxHEIGHT "
                   "--headless --software --frames COUNT\n--script FILE --capture BMP --report "
                   "JSON --dump RAMFILE --menu --no-resume --benchmark --realtime\n"
                   "--locale en|fr|es|ja|de|it|pt|ru|zh|ko\n"
                   "--mobile-preview --mobile-density NUMBER --mobile-insets "
                   "LEFT,TOP,RIGHT,BOTTOM\n"
                   "--live-report JSON (runtime diagnostics, refreshed once per second)\n";
            return 0;
        } else if (a == "--data-dir")
            data = fs::u8path(value());
        else if (a == "--import")
            o.importPath = value();
        else if (a == "--game")
            o.game = value();
        else if (a == "--locale") {
            o.locale = value();
            if (localeIndex(o.locale) < 0)
                throw std::runtime_error("Unsupported interface locale");
        } else if (a == "--size") {
            auto s = value();
            auto p = s.find('x');
            if (p == std::string::npos)
                throw std::runtime_error("Expected WIDTHxHEIGHT");
            o.width = std::stoi(s.substr(0, p));
            o.height = std::stoi(s.substr(p + 1));
            if (o.width < 192 || o.width > 16384 || o.height < 192 || o.height > 8192)
                throw std::runtime_error("Unsupported output dimensions");
        } else if (a == "--frames")
            o.frames = std::stoi(value());
        else if (a == "--headless")
            o.headless = true, o.realtime = false;
        else if (a == "--benchmark")
            o.realtime = false;
        else if (a == "--realtime")
            o.realtime = true;
        else if (a == "--software")
            o.software = true;
        else if (a == "--script")
            o.script = value();
        else if (a == "--report")
            o.report = value();
        else if (a == "--capture")
            o.capture = value();
        else if (a == "--dump")
            o.dump = value();
        else if (a == "--menu-only")
            o.menuOnly = true, o.menu = true;
        else if (a == "--xr-preview")
            o.xrPreview = std::stoi(value());
        else if (a == "--xr-options")
            o.xrOptions = true;
        else if (a == "--xr-capture")
            o.xrCapture = value();
        else if (a == "--startup-error")
            o.startupError = value();
        else if (a == "--watch-preview")
            o.watchPreview = o.mobilePreview = true;
        else if (a == "--watch-square")
            o.watchRound = false;
        else if (a == "--cold-scene")
            o.coldScene = true;
        else if (a == "--mobile-preview")
            o.mobilePreview = true;
        else if (a == "--mobile-density")
            o.mobileDensity = std::clamp(std::stof(value()), .5f, 5.f);
        else if (a == "--mobile-insets") {
            auto s = value();
            std::replace(s.begin(), s.end(), ',', ' ');
            std::istringstream v(s);
            if (!(v >> o.mobileInsets.left >> o.mobileInsets.top >> o.mobileInsets.right >>
                  o.mobileInsets.bottom))
                throw std::runtime_error("Expected four safe-area insets");
        } else if (a == "--live-report")
            o.liveReport = value();
        else if (a == "--menu")
            o.menu = true;
        else if (a == "--no-resume")
            o.noResume = true;
        else
            throw std::runtime_error("Unknown option: " + a);
    }
    if (data.empty()) {
        char *p = SDL_GetPrefPath("ValentinWittwe", "MarioCompilationUltra");
        if (!p)
            throw std::runtime_error("Cannot locate application data folder");
        data = fs::u8path(p);
        SDL_free(p);
    }
    data = fs::absolute(data);
    fs::create_directories(data);
    const bool interactive = !o.headless && o.frames < 0 && o.script.empty() && o.realtime;
#ifndef __ANDROID__
    forward.assign(args.begin() + 1, args.end());
    forward.insert(forward.end(), {"--data-dir", data.u8string()});
    if (interactive) {
        auto active = newerDesktopProgram(updateRoot(data, updateEdition(false)), MCU_VERSION);
        if (!active.empty() && launchUpdatedProgram(active, forward))
            return 0;
    }
#endif
    std::multimap<int, std::pair<std::string, std::string>> timeline;
    if (!o.script.empty()) {
        std::ifstream f(fs::u8path(o.script));
        if (!f)
            throw std::runtime_error("Cannot read input timeline");
        std::string line;
        while (std::getline(f, line)) {
            if (line.empty() || line[0] == '#')
                continue;
            std::istringstream s(line);
            int frame;
            std::string cmd, val;
            if (!(s >> frame >> cmd))
                throw std::runtime_error("Invalid input timeline");
            std::getline(s, val);
            if (!val.empty() && val[0] == ' ')
                val.erase(val.begin());
            timeline.emplace(frame, std::make_pair(cmd, val));
        }
    }
    auto instance = std::make_unique<App>(o, data);
    App &app = *instance;
    app.init();
#ifdef MCU_QUEST
    QuestPresentation xr(app);
    app.quest = &xr;
    xr.initialise();
#endif
    auto start = std::chrono::steady_clock::now();
    auto previous = start;
    double accumulator = 0;
    uint16_t held = 0;
    uint64_t liveReportAt = 0;
#ifdef _WIN32
    GamePriority<> gamePriority;
#endif
    for (int i = 0; !app.quit && (o.frames < 0 || i < o.frames); i++) {
        app.events();
        if (i == 1)
            app.softwareEnabled = interactive;
        app.pollSoftware();
#ifdef MCU_QUEST
        if (!xr.beginFrame()) {
            SDL_Delay(5);
            continue;
        }
#endif
        app.input();
        if (!o.script.empty())
            app.core.buttons[0] = held;
        auto range = timeline.equal_range(i);
        bool render = false;
        std::vector<std::string> captures;
        for (auto it = range.first; it != range.second; ++it) {
            auto &cmd = it->second.first;
            auto &v = it->second.second;
            // Let ImGui resolve a changed tab/locale before a later scripted capture.
            render |= cmd == "tab" || cmd == "language" || cmd == "menu" || cmd == "help" ||
                      cmd == "guide";
            if (cmd == "buttons")
                held = uint16_t(std::stoul(v, nullptr, 0));
            if (cmd == "capture") {
                captures.push_back(v);
                render = true;
            } else
                app.scriptCommand(cmd, v);
        }
        if (!o.script.empty())
            app.core.buttons[0] = held;
#ifdef _WIN32
        // Explicit real-time playback follows the same pacing in hidden benchmarks.
        gamePriority.update(o.realtime && app.settings.adaptiveResolution && app.core.loaded &&
                            !app.menu && !app.backgrounded && (app.focused || o.headless));
#endif
        if (o.realtime) {
            auto now = std::chrono::steady_clock::now();
            double dt = std::chrono::duration<double>(now - previous).count();
            previous = now;
            accumulator = std::min(accumulator + dt, .1);
            double step = 1 / app.core.fps;
            while (accumulator >= step) {
                app.tick();
                accumulator -= step;
            }
            if (app.menu)
                accumulator = 0;
        } else
            app.tick();
#ifdef MCU_QUEST
        if (xr.needsRedraw()) {
            xr.prepareRender();
            app.render();
            xr.rendered();
        }
        xr.endFrame();
#else
        if (o.realtime || i % 8 == 0 || render || app.capturingExamples() || i == o.frames - 1)
            app.render(!captures.empty());
#endif
        for (auto &p : captures)
            app.capture(fs::u8path(p));
        if (!o.liveReport.empty() && SDL_GetTicks64() - liveReportAt >= 1000) {
            liveReportAt = SDL_GetTicks64();
            app.report(
                fs::u8path(o.liveReport),
                std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
        }
    }
#ifndef MCU_QUEST
    app.render(!o.capture.empty());
#endif
    if (!o.capture.empty())
        app.capture(fs::u8path(o.capture));
    if (!o.dump.empty())
        atomicWrite(fs::u8path(o.dump),
                    {app.core.snapshot.ram.begin(), app.core.snapshot.ram.end()});
    if (!o.report.empty())
        app.report(fs::u8path(o.report),
                   std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count());
    restart = app.restartProgram;
    return 0;
}
#ifdef __ANDROID__
extern "C" int SDL_main(int argc, char **argv) {
#else
int main(int argc, char **argv) {
#endif
    std::vector<std::string> args;
    try {
#ifdef _WIN32
        int count = 0;
        wchar_t **wide = CommandLineToArgvW(GetCommandLineW(), &count);
        for (int i = 0; i < count; i++) {
            int n = WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, nullptr, 0, nullptr, nullptr);
            std::string s(size_t(n), 0);
            WideCharToMultiByte(CP_UTF8, 0, wide[i], -1, s.data(), n, nullptr, nullptr);
            s.pop_back();
            args.push_back(std::move(s));
        }
        LocalFree(wide);
#else
        for (int i = 0; i < argc; i++)
            args.emplace_back(argv[i]);
#endif
        fs::path restart;
        std::vector<std::string> forward;
        auto result = run(args, restart, forward);
        if (!restart.empty() && !launchUpdatedProgram(restart, forward))
            throw std::runtime_error("Could not restart the updated application");
        return result;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        if (std::find(args.begin(), args.end(), "--headless") == args.end())
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Mario Compilation Ultra", e.what(),
                                     nullptr);
        return 1;
    }
}
