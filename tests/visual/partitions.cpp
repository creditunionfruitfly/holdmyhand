#include "hair/guides.hpp"
#include "rig/hold.hpp"
#include "../sim/journey.hpp"
#include <iostream>

using namespace hmh;
int main(int argc, char** argv) try {
    if (argc < 2) return 1;
    const std::filesystem::path folder(argv[1]), path = folder / "her.hair.bin";
    engine::render::Scene scene;
    rig::Performance take(scene,folder);
    hair::Guides local(path), remote(path);
    std::vector<hair::Guides> workers;
    constexpr unsigned count = hair::cfg::guideStride;
    for (unsigned n = 0; n < count; ++n)
        workers.emplace_back(path).partition(n,count);
    try {
        (void)workers.front().apply({});
        return 2;
    } catch (const std::logic_error&) {}
    const bool full = argc == 3 && std::string_view(argv[2]) == "--full";
    std::uint64_t compared = 0;
    for (bool right : {false, true}) {
        run::Race race;
        rig::follow(take,run::Pose(race,0),right);
        local.begin(take.her);
        remote.begin(take.her,true);
        auto check = [&](double fraction) {
            rig::follow(take,run::Pose(race,fraction),right);
            local.sample(take.her,float(fraction));
            remote.sample(take.her,float(fraction));
            remote.consume([&](const hair::Guides::Motion& plan, std::span<hair::Strand> points) {
                for (auto& worker : workers) {
                    auto block = worker.apply(plan);
                    std::ranges::copy(block,points.begin());
                    points = points.subspan(block.size());
                }
                if (!points.empty()) throw std::logic_error("Incomplete motion batch");
            });
            for (unsigned i = 0; i < local.size(); ++i) {
                for (unsigned j = 0; j < hair::cfg::points; ++j) {
                    if (local.point(i,j) != remote.point(i,j)) throw std::logic_error("Guide drift");
                    ++compared;
                }
            }
        };
        check(0);
        constexpr unsigned clamped = unsigned(config::maxFrame*config::hz);
        unsigned batch = 1;
        while (race.now.finish == run::Finish::live) {
            for (unsigned i = 0; i < batch && race.now.finish == run::Finish::live; ++i) {
                race.step(journey::precision(race));
                rig::follow(take,run::Pose(race,1),right);
                const double dx = race.now.tether.her.x - race.before.tether.her.x;
                const double dz = rig::course(race.now.course).metres - rig::course(race.before.course).metres;
                local.step(take.her,dx,dz);
                remote.step(take.her,dx,dz);
            }
            check(.5);
            check(1); // interpolation without taking another step
            if (!full && batch == clamped) break;
            batch = 1 + batch % clamped;
        }
    }
    std::cout << "Identical guide points " << compared << " across " << count << " partitions\n";
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
