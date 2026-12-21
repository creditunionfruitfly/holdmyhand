#pragma once
#include "clock.hpp"
#include <filesystem>

namespace hmh::audio {
struct Stereo {
    float left = 0, right = 0;
    Stereo operator*(float a) const { return {left * a, right * a}; }
    Stereo operator+(Stereo b) const { return {left + b.left, right + b.right}; }
    Stereo& operator+=(Stereo b) { return *this = *this + b; }
};
static_assert(sizeof(Stereo) == 2 * sizeof(float));
Stereo pan(float x);

// The session prints are uncompressed PCM, decoded once before playback.
std::vector<Stereo> readStem(const std::filesystem::path& file,unsigned frames);
struct Library {
    std::vector<float> bank;
    std::vector<Stereo> bed;
    std::array<std::vector<Stereo>, scoreCount(true,true,true,true,true,true,true)*paceCount> music;
    explicit Library(const std::filesystem::path& folder,bool journey=false,bool desert=false,bool city=false,bool coast=false,bool inland=false,bool river=false,bool ice=false);
};

// Fixed take only. Independent faders, even when resuming mid-cue.
// Music is filled just ahead of playback and may change at bar boundaries.
struct Print {
    std::vector<Stereo> effects, voice;
    Print(const Library& session, const Plan& plan);
};
// The moving mix automates gains on the hardware voices, after queueing.
void renderBar(std::span<Stereo> out, const Library& session, const Bar& bar);
void renderBar(std::span<Stereo> out, const Library& session, const Plan& plan, const Bar& bar);
} // namespace hmh::audio
