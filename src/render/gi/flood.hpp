#pragma once
#include "grids.hpp"
#include "flood-config.hpp"
#include <algorithm>
#include <bit>
#include <fstream>
#include <span>

namespace hmh::gi::flood {
namespace ibl = engine::materials::ibl;
using grid::Environment;
constexpr unsigned face = side-2, bands = unsigned(Probe{}.size());
constexpr unsigned height = nx*ny, pitch = nz*bands + face*std::size(levels);
constexpr unsigned across = height-face, along = (nz-1)*3;
static_assert(std::endian::native==std::endian::little);
static_assert(height>face && nz<=face*std::size(levels) && last==grid::side*2);
static_assert(reference>=first+4*nz && reference<grid::side && second>=grid::side &&
              second+4*nz<=last && last+nz<=gloss && gloss+pitch-nz*bands<=3*grid::side);

constexpr unsigned packed(unsigned x, unsigned y) { return 4*(x+pitch*y); }

constexpr unsigned bandColumn(unsigned band) {
    return (band<4 ? first : band<8 ? second : last) + nz*(band%4);
}

inline auto address(unsigned column, unsigned y) {
    return ibl::channel(grid::atlasSize,column/grid::side,1+column%grid::side,y+1);
}

inline vec3 position(unsigned x, unsigned y, unsigned z) {
    const auto p = start + steps*vec3(x,y,z);
    return {p.x,p.y,-p.z};
}

inline Environment allocate() {
    auto field = Environment{pitch,height,std::vector<std::uint16_t>(pitch*height*4)};
    for (size_t k=3;k<field.rgba16f.size();k+=4) field.rgba16f[k]=0x3c00;
    return field;
}

constexpr std::uint32_t magic = 0x31434c46; // FLC1
using Header = std::array<std::uint32_t,4>;
inline Header metadata(const Environment& block) {
    return {magic,pitch,height,ibl::checksum(std::as_bytes(std::span(block.rgba16f)))};
}

inline void save(const Environment& block, const std::filesystem::path& path) {
    const auto header=metadata(block);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(header.data()),sizeof(Header));
    file.write(reinterpret_cast<const char*>(block.rgba16f.data()),std::streamsize(pitch*height*8));
    file.close();
    if (!file) throw std::runtime_error("Cannot write Flood Clock light");
}

// All the rectangles occupied by the incoming L2 and glossy lookups
// originally held exact repeats of another depth triple on the same row.
// Preflight the complete input before publishing a single changed texel.
inline void install(Environment& field, const Environment& block) {
    if (field.width!=grid::atlasSize*4 || field.height!=grid::atlasSize*3 ||
        block.width!=pitch || block.height!=height || block.rgba16f.size()!=4*pitch*height)
        throw std::invalid_argument("Flood Clock atlas size");
    engine::materials::validateEnvironment(field);
    const auto place=[](unsigned x, unsigned y) {
        const unsigned k=x/nz;
        return address(x<bands*nz ? bandColumn(k)+x%nz : gloss+(x-bands*nz),y);
    };
    auto out=field.rgba16f.data();
    const auto from=block.rgba16f.data();
    for (unsigned y=0;y<height;++y)
        for (unsigned x=0;x<pitch;++x) {
            const auto depth=out+place(x,y), ref=out+address(reference,y);
            if (!std::equal(depth,depth+4,ref))
                throw std::runtime_error("Paris shadow region no longer repeats");
            const auto p=from+packed(x,y);
            if (p[0]>=0x7c00 || p[1]>=0x7c00 || p[2]>=0x7c00 || p[3]!=0x3c00)
                throw std::runtime_error("Invalid Flood Clock sample");
        }
    for (unsigned y=0;y<height;++y)
        for (unsigned x=0;x<pitch;++x)
            std::copy_n(from+packed(x,y),4,out+place(x,y));
    grid::finish(field);
}

inline void load(Environment& field, const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    if (!file || file.tellg()!=std::streamoff(sizeof(Header)+pitch*height*8))
        throw std::runtime_error("Missing or incomplete Flood Clock light");
    Header header{};
    auto block=allocate();
    file.seekg(0).read(reinterpret_cast<char*>(header.data()),sizeof(header));
    file.read(reinterpret_cast<char*>(block.rgba16f.data()),std::streamsize(pitch*height*8));
    if (!file || header!=metadata(block)) throw std::runtime_error("Invalid Flood Clock light");
    install(field,block);
}
} // namespace hmh::gi::flood
