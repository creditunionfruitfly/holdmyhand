#include "audio/print.hpp"
#include <climits>
#include <cmath>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
using namespace hmh;
using namespace hmh::audio;
namespace fs = std::filesystem;

namespace {
using Track = std::vector<Stereo>;
constexpr unsigned scale = 1u << (editBits - 1);
constexpr unsigned bytes = editBits / CHAR_BIT;
static_assert(CHAR_BIT == 8 && editBits == 24);
constexpr const char* strips[]{"01-Reeds",     "02-Strings",    "03-Pulse",   "04-Quay",
                               "05-Her-shoes", "06-Your-shoes", "07-Sleeves", "08-Jump-and-slide",
                               "09-Pianos",    "10-Barrels",    "11-Girders", "12-Reactions"};
unsigned strip(Sound sound) {
    using enum Sound;
    if (sound <= rubber5)
        return 4;
    if (sound <= heel5)
        return 5;
    if (sound <= sleeve3)
        return 6;
    if (sound <= case3 || sound == snap)
        return 8;
    if (sound == land || sound == skid)
        return 7;
    if (sound == cask || sound == keg)
        return 9;
    if (sound == beam || sound == swing)
        return 10;
    if (sound <= smile)
        return 11;
    throw std::runtime_error("Unassigned motion cue");
}

int quantize(float v) {
    if (!std::isfinite(v) || std::abs(v) >= 1)
        throw std::runtime_error("Clipped track");
    return int(std::clamp(std::round(double(v) * scale), -double(scale), double(scale - 1)));
}

void wave(const fs::path& path, const Track& signal) {
    constexpr auto frameBytes = bytes * 2;
    constexpr auto payload = frameBytes * duration;
    std::vector<char> file;
    auto little = [&](unsigned n, unsigned count) {
        for (unsigned i = 0; i < count; ++i)
            file.push_back(char((n >> (i * CHAR_BIT)) & UCHAR_MAX));
    };
    auto tag = [&](std::string_view s) { file.insert(file.end(), s.begin(), s.end()); };
    tag("RIFF");
    little(36 + payload, 4);
    tag("WAVEfmt ");
    little(16, 4);
    little(1, 2);
    little(2, 2);
    little(rate, 4);
    little(rate * frameBytes, 4);
    little(frameBytes, 2);
    little(editBits, 2);
    tag("data");
    little(payload, 4);
    file.reserve(file.size() + payload);
    for (const auto p : signal) {
        little(unsigned(quantize(p.left)), bytes);
        little(unsigned(quantize(p.right)), bytes);
    }
    std::ofstream out;
    out.exceptions(std::ios::failbit | std::ios::badbit);
    out.open(path, std::ios::binary);
    out.write(file.data(), std::streamsize(file.size()));
    out.close();
}

void session(const fs::path& root, const fs::path& out, bool hand) {
    engine::render::Scene scene;
    rig::Performance pair(scene, root / "character");
    const Plan plan(pair, hand);
    Library lib(root / "audio");
    const Print take(lib, plan);
    const Clock clock;
    Track master(duration);
    for (const auto& bar : clock.sequence())
        renderBar(std::span(master).subspan(bar.first, bar.end - bar.first), lib, plan, bar);
    for (unsigned n = 0; n < duration; ++n)
        master[n] += take.voice[n] + take.effects[n];

    if (!out.empty()) {
        fs::create_directories(out / "Tracks");
        wave(out / "Reference.wav", master);
        std::ofstream cues;
        cues.exceptions(std::ios::failbit | std::ios::badbit);
        cues.open(out / "Cues.csv");
        cues << "track,clip,arrival_sample,source_frames\n";
        for (const auto& v : plan.voices)
            cues << strips[strip(v.sound)] << ',' << cueNames[unsigned(v.sound)] << ',' << v.arrival << ','
                 << v.clip().frames << '\n';
        cues.close();
    }
    // Sum the quantized samples as a DAW would, without printing a second
    // copy of the reflections or applying gain reduction a second time.
    std::vector<std::array<double, 2>> sum(duration);
    auto save = [&](unsigned i, const Track& track) {
        double peak = 0;
        for (unsigned n = 0; n < duration; ++n) {
            const auto s = track[n];
            sum[n][0] += quantize(s.left) / double(scale);
            sum[n][1] += quantize(s.right) / double(scale);
            peak = std::max(peak, double(std::max(std::abs(s.left), std::abs(s.right))));
        }
        if (!peak)
            throw std::runtime_error("Empty track");
        if (!out.empty())
            wave(out / "Tracks" / (std::string(strips[i]) + ".wav"), track);
    };
    const auto& tier = tiers[takeTier];
    for (unsigned i = 0; i < tier.files.size(); ++i) {
        const auto source = readStem(root / "audio" / tier.files[i], tier.bar * bars);
        Track part(duration);
        for (unsigned n = 0; n < duration; ++n) {
            const auto m = automation(plan, n);
            part[n] = source[n % source.size()] * (m.music * m.master);
        }
        save(i, part);
    }
    Track quay(duration);
    for (unsigned n = 0; n < duration; ++n) {
        const auto m = automation(plan, n);
        quay[n] = lib.bed[n] * (m.ambience * m.master);
    }
    save(3, quay);
    std::fill(lib.bed.begin(), lib.bed.end(), Stereo{});
    for (unsigned i = 4; i + 1 < std::size(strips); ++i) {
        Plan group = plan;
        std::erase_if(group.voices, [&](const auto& v) { return strip(v.sound) != i; });
        save(i, Print(lib, group).effects);
    }
    save(std::size(strips) - 1, take.voice);
    double error = 0;
    for (unsigned n = 0; n < duration; ++n) {
        error =
            std::max({error, std::abs(sum[n][0] - master[n].left), std::abs(sum[n][1] - master[n].right)});
    }
    // Half a PCM step per rounded stem, plus one float epsilon for summation.
    if (error > .5 * std::size(strips) / scale + std::numeric_limits<float>::epsilon())
        throw std::runtime_error("Tracks failed to reconstruct stereo print");
    std::cout << (hand ? "Right" : "Left") << " " << std::size(strips) << " tracks, peak difference "
              << 20 * std::log10(error) << " dBFS\n";
}
} // namespace

int main(int argc, char** argv) try {
    if (argc != 3)
        throw std::runtime_error("Use paris-session assets <new-folder|--verify>");
    const fs::path dest(argv[2]);
    const bool verify = dest == "--verify";
    if (!verify && fs::exists(dest))
        throw std::runtime_error("Use a new folder to preserve previous edits");
    for (bool hand : {false, true})
        session(argv[1], verify ? fs::path{} : dest / (hand ? "Right" : "Left"), hand);
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
