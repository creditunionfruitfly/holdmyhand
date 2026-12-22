#pragma once
#include "ui/panel.hpp"
#include "render/pipeline.hpp"
#include <windows.h>
#include <Xinput.h>
#include <optional>
#ifdef ENGINE_STUDIO_BENCHMARK
#include <vector>
#include <iostream>
#endif
#include <limits>
#include <cmath>

namespace hmh::desktop {
using input::Command;
using ui::Intent, ui::Nav, ui::Screen, ui::Panel;

inline std::string code(WPARAM key) {
    if (key>='A' && key<='Z') return std::string("Key")+char(key);
    if (key>='0' && key<='9') return std::string("Digit")+char(key);
    switch (key) {
    case VK_ESCAPE: return "Escape";
    case VK_SPACE: return "Space";
    case VK_RETURN: return "Enter";
    case VK_LEFT: return "ArrowLeft";
    case VK_RIGHT: return "ArrowRight";
    case VK_UP: return "ArrowUp";
    case VK_DOWN: return "ArrowDown";
    default: return {};
    }
}

inline std::optional<Nav> navigation(WPARAM key) {
    switch (key) {
    case VK_ESCAPE: return Nav::back;
    case VK_RETURN: return Nav::accept;
    case VK_LEFT: return Nav::left;
    case VK_RIGHT: return Nav::right;
    case VK_UP: return Nav::up;
    case VK_DOWN: return Nav::down;
    default: return {};
    }
}

int paris(HWND,Player&,ui::PanelArt&,std::uint32_t,std::optional<bool>,bool,unsigned,const std::filesystem::path&,bool,bool);

#ifdef ENGINE_STUDIO_BENCHMARK
struct Timings {
    struct Row {
        double tick, ms;
        engine::gpu::BenchmarkSample gpu;
        std::array<double,FrameTimes::count> cpu;
    };
    std::vector<Row> rows;
    void print() const {
        for (const auto& [at, ms, gpu, cpu] : rows) {
            std::cout << "FRAME " << at << ' ' << ms << ' ' << gpu.gpuMs << ' ' << gpu.lightMs
                      << ' ' << gpu.sceneMs << ' ' << gpu.resolveMs << ' ' << gpu.videoBytes;
            for (double value : cpu) std::cout << ' ' << value;
            std::cout << '\n';
        }
    }
};
#endif

struct Pad {
    DWORD index = XUSER_MAX_COUNT;
    input::Pad before{};
    XINPUT_VIBRATION sent{};
    void vibrate(audio::Rumble levels) {
        if (index==XUSER_MAX_COUNT) return;
        const auto motor = [](float v) { return WORD(std::lround(v * std::numeric_limits<WORD>::max())); };
        XINPUT_VIBRATION msg{motor(levels.low),motor(levels.high)};
        if (msg.wLeftMotorSpeed!=sent.wLeftMotorSpeed || msg.wRightMotorSpeed!=sent.wRightMotorSpeed)
            if (XInputSetState(index,&msg)==ERROR_SUCCESS) sent=msg;
    }
    ~Pad() { vibrate({}); }

    bool read(input::Controls& controls) {
        XINPUT_STATE state{};
        if (index==XUSER_MAX_COUNT) {
            for (DWORD i=0;i<XUSER_MAX_COUNT;++i)
                if (XInputGetState(i,&state)==ERROR_SUCCESS) { index=i; break; }
            if (index==XUSER_MAX_COUNT) return false;
        } else if (XInputGetState(index,&state)!=ERROR_SUCCESS) {
            index=XUSER_MAX_COUNT;
            before.reset();
            sent={};
            return false;
        }
        const auto& pad=state.Gamepad;
        // W3C standard gamepad order used by the browser and commands.hpp.
        constexpr WORD mask[]{XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_Y,
            XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,0,0,
            XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB,
            XINPUT_GAMEPAD_DPAD_UP,XINPUT_GAMEPAD_DPAD_DOWN,XINPUT_GAMEPAD_DPAD_LEFT,XINPUT_GAMEPAD_DPAD_RIGHT};
        static_assert(std::size(mask)==std::size(input::buttons));
        for (unsigned i=0;i<std::size(mask);++i)
            controls.pressed[i]=(pad.wButtons&mask[i])!=0;
        controls.pressed[6]=pad.bLeftTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
        controls.pressed[7]=pad.bRightTrigger>XINPUT_GAMEPAD_TRIGGER_THRESHOLD;
        controls.stick=input::axis(pad.sThumbLX);
        return true;
    }
};
} // namespace hmh::desktop
