#include "render/gi/day.hpp"
#include "render/gi/road.hpp"
#include "world/paris.hpp"
#include <chrono>
#include <fstream>
#include <future>
#include <iostream>
#include <thread>

using namespace hmh;
namespace grid = gi::grid;

// Native bake only. Each row owns disjoint atlas texels. Join all jobs on
// failure and leave replacement of the last good pack to the caller.
template <class Work> void rows(unsigned count, unsigned jobs, Work fn) {
    std::vector<std::future<void>> results;
    for (unsigned i = 0; i < jobs; ++i) {
        results.emplace_back(std::async(std::launch::async, [&, i] {
            for (auto n = i; n < count; n += jobs)
                fn(n);
        }));
    }
    for (auto& job : results)
        job.get();
}

int main(int argc, char** argv) try {
    if (argc != 5)
        throw std::runtime_error("Expected scene, leaf coverage, destination and worker count");
    const unsigned jobs = unsigned(std::stoul(argv[4]));
    if (!jobs || jobs > std::max(1u, std::thread::hardware_concurrency()))
        throw std::runtime_error("Invalid worker count");
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    const auto lap = [&](const char* what) {
        const auto now = Clock::now();
        std::cout << what << " in " << std::chrono::duration<double>(now - start).count() << " s"
                  << std::endl;
        start = now;
    };
    engine::render::Scene scene;
    quay::Paris kit;
    kit.load(scene, argv[1]);
    std::ifstream mask(argv[2], std::ios::binary);
    std::vector<std::uint8_t> coverage(std::istreambuf_iterator<char>(mask), {});
    const auto skyWidth = scene.textures.at(kit.sky).width;
    const gi::SolarDisc disc(gi::Hemisphere{scene.textures.at(kit.sky)});
    const auto tracer = gi::daylight(scene, scene.textures.at(kit.sky), std::move(coverage));
    scene = {};
    const auto& mesh = tracer.surfaces();
    float x = grid::minimumX;
    for (const auto& t : mesh.triangles())
        x = std::max({x, t.a.x, t.b.x, t.c.x});
    const auto sun = gi::sunlight();
    std::cout << mesh.triangles().size() << " triangles, " << jobs << " workers. ";
    lap("Acceleration structure built");
    auto out = grid::allocate();
    rows(grid::nz, jobs, [&](unsigned z) { grid::traceRow(out, tracer, z); });
    std::cout << grid::samples << " probes, " << grid::samples * gi::transport::paths << " paths. ";
    lap("Irradiance solved");
    rows(grid::rows, jobs, [&](unsigned y) { grid::shadowRow(out, mesh, sun, x + grid::stepMetres, y); });
    lap("Static sunlight traced");
    rows(2, std::min(jobs, 2u), [&](unsigned river) { grid::reflections(out, tracer, river != 0); });
    lap("Reflections captured");
    rows(grid::stripRows, jobs, [&](unsigned y) { grid::contactRow(out, mesh, y); });
    std::cout << grid::contactColumns * (grid::contactIntervals + 1) << " pavement samples. ";
    lap("Contact field integrated");
    rows(grid::reachSide, jobs, [&](unsigned y) { grid::reachRow(out, mesh, disc, y); });
    std::cout << grid::reachSide * grid::reachSide << " water samples, " << disc.samples.size()
              << " solar emitters. ";
    lap("Solar visibility traced");
    rows(grid::reachSide, jobs, [&](unsigned x) { grid::archColumn(out, tracer, x); });
    lap("Bridge reflected");
    grid::RoadLight road(disc, skyWidth);
    rows(grid::roadSteps + 1, jobs, [&](unsigned y) { road.row(mesh, y); });
    road.write(out);
    std::cout << grid::roadPixels << " paving samples. ";
    lap("Penumbrae integrated");
    grid::finish(out);
    const auto bytes = engine::materials::encodeEnvironment(out);
    std::ofstream file(argv[3], std::ios::binary);
    file.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    file.close();
    if (!file)
        throw std::runtime_error("Failed to store stage lighting");
    lap("Validated and saved");
} catch (const std::exception& e) {
    std::cerr << e.what() << '\n';
    return 1;
}
