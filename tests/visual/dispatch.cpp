#include "render/review.hpp"
#include "density.hpp"
#include <set>
#include <cstring>
#include <iostream>
#include <numeric>
#include <optional>

using namespace hmh;
using namespace hmh::config;
namespace {
std::optional<hair::Job> pending;
hair::Packet packet;

void defer(hair::Job job) {
    if (pending) throw std::logic_error("Overlapping samples");
    packet.capture(job);
    pending.emplace(job);
}

struct Isolated {
    engine::render::Scene scene;
    hair::Guides guides;
    hair::Cards cards;
    explicit Isolated(const std::filesystem::path& folder)
        : guides(folder / "her.hair.bin"), cards(scene, guides, 0) {}

    void deliver() {
        auto job = pending.value();
        pending.reset();
        guides.restore(packet.head, packet.points);
        cards.update(scene, guides, packet.eye, packet.sun);
        const auto shadow = cards.opacity().shadow();
        if (job.vertices.size() != scene.vertices.size() || job.shadow.size() != shadow.size())
            throw std::logic_error("Unexpected buffer size");
        std::ranges::copy(scene.vertices, job.vertices.begin());
        std::ranges::copy(shadow, job.shadow.begin());
        const auto& draw = scene.draws.front();
        job.draw.minimum = draw.minimum;
        job.draw.maximum = draw.maximum;
    }
};
} // namespace

int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    Track track(false);
    Review review(track, argv[1], false);
    Isolated remote(argv[1]);
    std::set<unsigned> previous;
    for (unsigned stride : {density::performance,density::balanced}) {
        hair::Guides subset(std::filesystem::path(argv[1])/"her.hair.bin",stride);
        if (subset.size() != hair::cfg::guides/stride || subset.parting() != remote.guides.parting())
            return 5;
        std::set<unsigned> ids;
        for (unsigned i = 0; i < subset.size(); ++i) {
            unsigned origin = 0;
            while (origin < remote.guides.size() && remote.guides.rest(origin) != subset.rest(i))
                ++origin;
            if (origin == remote.guides.size() || !ids.insert(origin).second) return 6;
        }
        if (!std::ranges::includes(ids,previous)) return 7;
        previous = ids;
        const auto start = reinterpret_cast<const std::byte*>(&packet);
        const auto end = reinterpret_cast<const std::byte*>(packet.active(subset).data() + subset.size());
        if (start + packet.bytes(subset) != end || packet.bytes(subset) >= sizeof(packet)) return 8;
    }
    auto& scene = track.scene;
    const auto vertices = std::span(scene.vertices).subspan(scene.deform.firstVertex);
    const auto& hairDraw = scene.draws.back();
    std::vector<unsigned> frames{shockFrame, leapFrame, panicFrame, slideFrame, joyFrame, smileFrame};
    if (argc == 3 && std::string_view(argv[2]) == "--full") {
        frames.resize(lastFrame + 1);
        std::iota(frames.begin(), frames.end(), 0u);
    }
    for (bool right : {false, true}) {
        for (auto frame : frames) {
            const ReviewOptions options{right ? View::face : View::eyes, right ? Light::edge : Light::low, right};
            const auto place = [&](double t, bool queued) {
                const auto view = review.place(t, options, float(width) / height, queued ? defer : nullptr);
                if (queued) {
                    remote.deliver();
                    review.finish();
                }
                return view;
            };
            const double previous = std::max(0., frame - .5);
            place(previous, false);
            const auto camera = place(frame, false);
            const auto bounds = hairDraw;
            const std::vector expected(vertices.begin(), vertices.end());
            place(previous, true);
            const auto separate = place(frame, true);
            if (camera.eye != separate.eye || camera.forward != separate.forward ||
                bounds.minimum != hairDraw.minimum || bounds.maximum != hairDraw.maximum ||
                std::memcmp(vertices.data(), expected.data(), vertices.size_bytes())) {
                std::cerr << "Different output at frame " << frame << " right=" << right << '\n';
                return 2;
            }
        }
    }
    try {
        remote.guides.restore(packet.head, std::span(packet.points).subspan(1));
        return 3;
    } catch (const std::logic_error&) {}
    try {
        review.guides.restore(packet.head, packet.points);
        return 4;
    } catch (const std::logic_error&) {}
    std::cout << 2 * frames.size() << " poses. Compared all " << vertices.size() << " deforming vertices including previous positions\n";
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
