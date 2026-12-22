#include "audio/print.hpp"
#include <algorithm>
#include <fstream>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <cmath>

using namespace hmh;
using namespace hmh::audio;
namespace fs = std::filesystem;

float listen(const Library& session, const Plan& plan, const Print& take, const Clock& clock,
             const fs::path& path = {}) {
    float peak = 0;
    double power = 0;
    std::vector<Stereo> score(duration);
    for (const auto& bar : clock.sequence()) {
        auto dst=std::span(score).subspan(bar.first, bar.end-bar.first);
        renderBar(dst,session,bar);
        const auto old=session.music[bar.previous].at(bar.former());
        const auto fresh=session.music[bar.tier].at(bar.offset()+overlap);
        if (dst.front().left!=old.left || dst.front().right!=old.right ||
            dst[overlap].left!=fresh.left || dst[overlap].right!=fresh.right)
            throw std::runtime_error("Unexpected live bar seam");
        renderBar(dst,session,plan,bar);
    }
    for (unsigned i = 0; i < duration; ++i) {
        // Bound any independent gain selection from silence to unity,
        // even if muting one bus removes phase cancellation.
        const auto v = take.voice[i], f = take.effects[i], s = score[i];
        peak = std::max({peak, std::abs(v.left) + std::abs(f.left) + std::abs(s.left),
                         std::abs(v.right) + std::abs(f.right) + std::abs(s.right)});
        const auto mixed = v + f + s;
        score[i] = mixed;
        power += mixed.left * mixed.left + mixed.right * mixed.right;
    }
    if (!(power > 0 && std::isfinite(power) && peak < 1))
        throw std::runtime_error("Silent or clipping take");
    if (!path.empty()) {
        std::ofstream file(path, std::ios::binary);
        file.write(reinterpret_cast<const char*>(score.data()),
                   std::streamsize(score.size() * sizeof(Stereo)));
        file.close();
        if (!file)
            throw std::runtime_error("Could not print review");
    }
    return peak;
}

int main(int argc, char** argv) try {
    if (argc < 2 || argc > 3)
        return 1;
    const fs::path root(argv[1]);
    {
        const Library shortRoute(root / "audio",true);
        if (shortRoute.bank.size()!=sharedFrames+lockFrames || shortRoute.bed.size()!=journeyLength ||
            !shortRoute.music[2*paceCount].empty()) return 9;
    }
    {
        const Library sand(root / "audio",true,true);
        if(sand.bank.size()!=sharedFrames+lockFrames+sandFrames || sand.bed.size()!=roadLength ||
           !sand.music[3*paceCount].empty()) return 10;
    }
    {
        const Library rain(root / "audio",true,true,true);
        if(rain.bank.size()!=sharedFrames+lockFrames+sandFrames+streetFrames || rain.bed.size()!=cityLength ||
           !rain.music[4*paceCount].empty()) return 11;
    }
    {
        const Library beach(root/"audio",true,true,true,true);
        if (beach.bank.size()!=clips[unsigned(Sound::wirewind)].offset ||
            beach.bed.size()!=coastLength || !beach.music[5*paceCount].empty()) return 12;
    }
    {
        const Library outback(root/"audio",true,true,true,true,true);
        if (outback.bank.size()!=clips[unsigned(Sound::riverside)].offset ||
            outback.bed.size()!=creekLength || !outback.music[6*paceCount].empty()) return 13;
    }
    {
        const Library pier(root/"audio",true,true,true,true,true,true);
        if(pier.bank.size()!=clips[unsigned(Sound::glacier)].offset ||
           pier.bed.size()!=pierLength || !pier.music[7*paceCount].empty()) return 14;
    }
    {
        const Library shelf(root/"audio",true,true,true,true,true,true,true);
        if (shelf.bank.size()!=clips[unsigned(Sound::lift)].offset ||
            shelf.bed.size()!=shelfLength || !shelf.music[8*paceCount].empty()) return 15;
    }
    const Library session(root / "audio",true,true,true,true,true,true,true,true);
    if (session.bank.size() != clips[std::size(clips)-1].offset + clips[std::size(clips)-1].frames ||
        session.bed.size()!=flightLength) return 5;
    // Cross every neighbouring pair at all outgoing and incoming tempi.
    // The last three arrangements share just one bank of flight cues.
    for (unsigned stage=1;stage<arrangements;++stage)
    for (unsigned old=0;old<paceCount;++old) for (unsigned next=0;next<paceCount;++next) {
        const auto from=(stage-1)*paceCount;
        Clock both(old+from,true,true,true,true,true,true,true,true);
        const auto at=both.request(next+paceCount+from,duration*stage);
        const auto bar=both.at(at);
        std::vector<Stereo> fade(bar.end-at);
        renderBar(fade,session,bar);
        const auto first=session.music.at(old+from).at(bar.former());
        if (fade.front().left!=first.left || fade.front().right!=first.right) return 6;
        const auto tap=fade.size()/2;
        const auto a=session.music.at(next+from).at(bar.offset()+tap);
        const auto b=session.music.at(next+paceCount+from).at(bar.offset()+tap);
        const auto mid=(a+b)*std::sqrt(.5f);
        if (std::abs(mid.left-fade[tap].left)>std::numeric_limits<float>::epsilon() ||
            std::abs(mid.right-fade[tap].right)>std::numeric_limits<float>::epsilon()) return 7;
        for (auto sample:fade)
            if (!(std::abs(sample.left)<1 && std::abs(sample.right)<1)) return 8;
    }
    engine::render::Scene scene;
    rig::Performance pair(scene, root / "character");
    const auto left = pan(-1), right = pan(1), centre = pan(0);
    if (left.left != 1 || left.right != 0 || right.right != 1 || right.left != 0 ||
        centre.left != centre.right)
        return 2;
    float highest = 0;
    for (bool mirrored : {false, true}) {
        Plan plan(pair, mirrored);
        Print take(session, plan);
        if (take.voice.front().left != 0 || take.effects.front().right != 0)
            return 3;
        for (unsigned tier = 0; tier < std::size(tiers); ++tier) {
            Clock clock(tier);
            fs::path file;
            if (argc == 3 && tier == takeTier)
                file = fs::path(argv[2]) / (mirrored ? "right.f32" : "left.f32");
            highest = std::max(highest, listen(session, plan, take, clock, file));
            for (unsigned n = 0; n < std::size(tiers); ++n)
                clock.request((tier + n + 1) % std::size(tiers), clock.sequence()[n].end);
            highest = std::max(highest, listen(session, plan, take, clock));
        }
    }
    std::cout << "Peak bound over stereo prints and switches " << highest << '\n';
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 4;
}
