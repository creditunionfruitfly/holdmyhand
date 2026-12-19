#include "render/pipeline.hpp"
#include <windows.h>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <iostream>
#include <string_view>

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
    bool smoke = false;
    std::uint32_t seed = cfg::seed;
    for (int i = 1; i < argc; ++i) {
        std::string_view option(argv[i]);
        if (option == "--smoke") smoke = true;
        else if (option == "--seed" && i + 1 < argc) {
            std::string_view value(argv[++i]);
            auto [end, error] = std::from_chars(value.data(), value.data() + value.size(), seed);
            if (error != std::errc{} || end != value.data() + value.size()) return 2;
        } else return 2;
    }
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
    Player player({.width = cfg::width, .height = cfg::height, .shaderDirectory = shaders,
                   .window = window.handle, .preferLowPower = false}, seed);
    std::cout << "D3D12 adapter=" << player.adapter() << " tracing=" << std::boolalpha
              << player.tracing() << std::endl;
    using Clock = std::chrono::steady_clock;
    auto previous = Clock::now();
    for (;;) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) return smoke ? 1 : 0;
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (!GetClientRect(window.handle, &rect)) return 1;
        if (IsIconic(window.handle) || !rect.right || !rect.bottom) {
            WaitMessage();
            previous = Clock::now();
            continue;
        }
        auto now = Clock::now();
        double seconds = std::chrono::duration<double>(now - previous).count();
        previous = now;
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
