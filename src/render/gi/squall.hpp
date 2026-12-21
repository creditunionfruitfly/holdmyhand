#pragma once
#include "tide.hpp"
#include "squall-config.hpp"
#include <fstream>

namespace hmh::gi::squall {
using Texture=engine::render::Texture;
inline constexpr auto rows=width/4;
inline constexpr auto size=width*rows*4;
using Header=std::array<std::uint32_t,4>;
inline Header header(const tide::Plane& sky) {
    return {0x314c5153,width,rows,tide::ibl::checksum(std::as_bytes(std::span(sky)))};
}
inline void save(const tide::Plane& sky,const std::filesystem::path& path) {
    const auto h=header(sky);
    std::ofstream file(path,std::ios::binary);
    file.write(reinterpret_cast<const char*>(h.data()),sizeof(h));
    file.write(reinterpret_cast<const char*>(sky.data()),std::streamsize(sky.size()));
    file.close();
    if(!file) throw std::runtime_error("Writing the Atlantic atmosphere");
}
inline Texture load(const std::filesystem::path& path) {
    std::ifstream file(path,std::ios::binary|std::ios::ate);
    Header h{};
    if(!file || file.tellg()!=std::streamoff(sizeof(h)+size))
        throw std::runtime_error("Incomplete Atlantic atmosphere");
    Texture result{"Over the reef",width,rows,1,engine::render::Format::rgba8,{}};
    result.bytes.resize(size);
    file.seekg(0).read(reinterpret_cast<char*>(h.data()),sizeof(h));
    file.read(reinterpret_cast<char*>(result.bytes.data()),size);
    if(!file || h!=header(result.bytes)) throw std::runtime_error("Damaged atmosphere");
    return result;
}
} // namespace hmh::gi::squall
