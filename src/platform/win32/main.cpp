#include "render/pipeline.hpp"
#include "lookdev.hpp"
#include "keys.hpp"
#include "density.hpp"
#include "sound.hpp"
#include <windows.h>
#include <algorithm>
#include <array>
#include <charconv>
#include <chrono>
#include <cmath>
#include <iostream>
#include <string_view>
#include <vector>

using namespace hmh;
namespace cfg = hmh::config;

static LRESULT CALLBACK procedure(HWND window, UINT message, WPARAM key, LPARAM data) {
    if (message == WM_CLOSE || (message == WM_KEYDOWN && key == VK_ESCAPE)) {
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(window, message, key, data);
}

int main(int argc, char** argv) try {
    // Smoke without an explicit scene runs the fixed foundation replay.
    const bool smoke = std::any_of(argv+1,argv+argc,[](std::string_view arg){ return arg=="--smoke"; });
    bool timing = false, practice = false;
#ifdef ENGINE_STUDIO_BENCHMARK
    desktop::Timings timings;
#endif
    bool finale=flight::enabled && !smoke;
    bool ice=finale || polar::enabled;
    bool river=ice || neva::enabled;
    bool inland=river || australia::enabled;
    bool coast=inland || miami::enabled;
    bool city=coast || tokyo::enabled;
    bool desert=sahara::enabled || city;
    bool journey=temple::enabled || desert;
    bool live = run::rules::enabled || journey;
    std::optional<bool> hand;
    auto mode = density::modes[1];
    bool inspect = studio::enabled, paused = false, cut = true;
    ReviewOptions options;
    unsigned start = 0;
    constexpr std::array<std::string_view, 8> views{
        "eyes", "front", "side", "rear", "face", "grip", "palm", "angle"};
    constexpr std::array<std::string_view, 3> lights{"soft", "low", "edge"};
    std::uint32_t seed = cfg::seed;
    for (int i = 1; i < argc; ++i) {
        std::string_view option(argv[i]);
        if (option == "--smoke") continue;
        else if (option == "--practice") practice = true;
#ifdef ENGINE_STUDIO_BENCHMARK
        else if (option == "--timing") timing = true;
#endif
        else if ((option == "--seed" || option == "--frame") && i + 1 < argc) {
            std::string_view value(argv[++i]);
            unsigned result;
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), result);
            if (error != std::errc{} || end != value.data() + value.size()) return 2;
            if (option == "--seed") seed = result;
            else {
                if (result > cfg::lastFrame) return 2;
                start = result;
                paused = true;
            }
        } else if (i + 1 < argc) {
            const std::string_view value(argv[++i]);
            if (option=="--scene" && (value=="play" || value=="journey" || value=="sahara" || value=="tokyo" || value=="miami" || value=="australia" || value=="neva" || value=="polar" || value=="finale")) {
                live=true;
                finale=value=="finale";
                ice=finale || value=="polar";
                river=ice || value=="neva";
                inland=river || value=="australia";
                coast=inland || value=="miami";
                city=coast || value=="tokyo";
                desert=city || value=="sahara";
                journey=desert || value=="journey";
            } else if (option=="--scene" && value=="lookdev") { inspect=true; live=journey=desert=city=coast=inland=river=ice=finale=false; }
            else if (option == "--quality") {
                constexpr std::string_view modes[]{"performance","balanced","high","cinematic","smooth"};
                const auto it = std::ranges::find(modes,value);
                if (it==std::end(modes)) return 2;
                mode = density::modes[it-std::begin(modes)];
            }
            else if (option == "--stage" && value == "paris") options.paris = true;
            else if (option == "--hand" && (value == "left" || value == "right")) hand = options.right = value == "right";
            else if (option == "--view") {
                auto it = std::ranges::find(views, value);
                if (it == views.end()) return 2;
                options.view = static_cast<View>(it - views.begin());
            } else if (option == "--light") {
                auto it = std::ranges::find(lights, value);
                if (it == lights.end()) return 2;
                options.light = static_cast<Light>(it - lights.begin());
            } else return 2;
        } else return 2;
    }
    if (practice && (!desert || timing)) return 2;
    if (live && paused) return 2;
    if (paused && (!inspect || smoke)) return 2;
    if (timing && !(smoke && (live || (inspect && options.paris)))) return 2;
    double frame = start;
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.lpfnWndProc = procedure;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"HoldMyHand";
    RECT rect{0, 0, cfg::width, cfg::height};
    if (!RegisterClassW(&wc) || !AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE))
        throw std::runtime_error("Unable to register the player window");
    struct Window {
        HWND handle;
        ~Window() { if (handle) DestroyWindow(handle); }
    } window{CreateWindowW(wc.lpszClassName, L"Hold My Hand: Chaos Run", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
        nullptr, nullptr, wc.hInstance, nullptr)};
    if (!window.handle) throw std::runtime_error("Unable to create the player window");
    ShowWindow(window.handle, SW_SHOW);
    const auto shaders = std::filesystem::absolute(argv[0]).parent_path() / "shaders";
    ui::PanelArt panel;
    Player player({.width = cfg::width, .height = cfg::height, .shaderDirectory = shaders,
                   .window = window.handle, .preferLowPower = false}, seed, inspect || live, options.paris || live, timing,
                   live,live ? mode.stride : hair::cfg::guideStride,
                   live ? mode.samples : studio::stillSamples, live ? &panel : nullptr,journey,desert,city,coast,inland,river,ice,finale);
    std::cout << "D3D12 adapter=" << player.adapter() << " tracing=" << std::boolalpha
              << player.tracing() << std::endl;
    if (live) return desktop::paris(window.handle,player,panel,seed,hand,smoke,mode.width,
                                    shaders.parent_path() / "assets/audio",timing,practice);
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    [[maybe_unused]] const auto epoch = previous;
    std::unique_ptr<audio::Playback> sound;
    auto silence = [&](const std::exception& error) {
        sound.reset();
        std::cerr << "Continuing without sound. " << error.what() << std::endl;
    };
    if (player.parisTake() && !smoke)
        std::cout << "A sound / T tempo / F9 effects / F10 voice / F11 music" << std::endl;
    for (;;) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) return smoke ? 1 : 0;
            if (inspect && !smoke && message.message == WM_KEYDOWN) {
                const auto key = message.wParam;
                const bool repeat = (message.lParam & (1L << 30)) != 0;
                if (key == VK_ESCAPE) return 0;
                if (repeat && key != VK_LEFT && key != VK_RIGHT) continue;
                if (player.parisTake() && (key == 'A' || key == 'T' || (key >= VK_F9 && key <= VK_F11))) {
                    try {
                        if (key == 'A') {
                            if (sound) sound.reset();
                            else {
                                sound = std::make_unique<audio::Playback>(shaders.parent_path() / "assets/audio");
                                if (frame >= cfg::lastFrame) frame = 0;
                                paused = false;
                                sound->play(*player.parisTake(),options.right,frame);
                            }
                            previous = Clock::now();
                            cut = true;
                        } else if (sound && key == 'T') sound->tempo();
                        else if (sound) sound->adjust(unsigned(key - VK_F9));
                    } catch (const std::exception& error) { silence(error); }
                    continue;
                }
                if (key == VK_SPACE) {
                    if (frame >= cfg::lastFrame) frame = 0;
                    paused = !paused;
                } else if (key == VK_LEFT || key == VK_RIGHT || key == VK_HOME) {
                    const auto next = key == VK_HOME ? 0. : std::round(frame) + (key == VK_LEFT ? -1 : 1);
                    frame = std::clamp(next, 0., double(cfg::lastFrame));
                    paused = true;
                } else if (key >= VK_F1 && key <= VK_F8) {
                    frame = studio::cues[key - VK_F1];
                    paused = true;
                } else if (key >= '1' && key <= '8') options.view = static_cast<View>(key - '1');
                else if (key == 'M') {
                    options.right = !options.right;
                    paused = true;
                } else if (key == 'L') options.light = static_cast<Light>((unsigned(options.light) + 1) % lights.size());
                else continue;
                if (sound && (paused || key == VK_SPACE)) {
                    try {
                        if (paused) sound->stop();
                        else sound->play(*player.parisTake(),options.right,frame);
                    } catch (const std::exception& error) { silence(error); }
                }
                cut = true;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (!GetClientRect(window.handle, &rect)) return 1;
        if (IsIconic(window.handle) || !rect.right || !rect.bottom) {
            if (sound && !paused) {
                sound->stop();
                paused = true;
            }
            WaitMessage();
            previous = Clock::now();
            continue;
        }
        auto now = Clock::now();
        double seconds = std::chrono::duration<double>(now - previous).count();
        previous = now;
        if (inspect) {
            if (!paused && !cut) {
                try {
                    const double next = sound ? sound->frame() : frame + std::min(seconds, cfg::maxFrame) * cfg::hz;
                    frame = std::min(double(cfg::lastFrame), next);
                } catch (const std::exception& error) { silence(error); }
            }
            player.inspect(frame, unsigned(rect.right), unsigned(rect.bottom), options, cut);
#ifdef ENGINE_STUDIO_BENCHMARK
            if (timing) {
                // Pipeline waits here for the submitted frame. Keep the wait
                // out of CPU draw times and report the serialized cadence.
                const auto gpu = player.stamps();
                if (frame > 0) timings.rows.push_back({frame, std::chrono::duration<double,std::milli>(now-epoch).count(),
                                                 gpu, player.cpuTimes().ms});
            }
#endif
            cut = false;
            if (frame >= cfg::lastFrame && !paused) {
                std::cout << "Performance complete hand=" << (options.right ? "right" : "left")
                          << " frames=" << cfg::lastFrame + 1 << std::endl;
#ifdef ENGINE_STUDIO_BENCHMARK
                if (timing) timings.print();
#endif
                if (smoke) return player.tracing() ? 1 : 0;
                if (sound) sound->stop();
                paused = true;
            }
            continue;
        }
        if (smoke) seconds = std::min(seconds, double(cfg::smokeTicks - player.state().tick) / cfg::hz);
        player.frame(seconds, unsigned(rect.right), unsigned(rect.bottom));
        if (smoke && player.state().tick == cfg::smokeTicks) {
            std::cout << "Autoplay complete ticks=" << player.state().tick
                      << " metres=" << player.state().metres << '\n';
            return player.tracing() ? 1 : 0;
        }
    }
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
