#include "record.hpp"
#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace hmh::hair {
using namespace cfg;
namespace {
void require(bool ok) {
    if (!ok)
        throw std::runtime_error("Invalid groom motion recording");
}
} // namespace
Record::Record(const std::filesystem::path& path) {
    static_assert(std::endian::native == std::endian::little);
    std::ifstream in(path, std::ios::ate | std::ios::binary);
    const auto size = in.tellg();
    in.exceptions(std::ios::badbit | std::ios::failbit);
    in.seekg(0);
    auto expected = header;
    in.read(reinterpret_cast<char*>(expected.data()), sizeof(header));
    in.read(reinterpret_cast<char*>(offset.data()), sizeof(offset));
    require(header == expected && !offset.front() && std::is_sorted(offset.begin(), offset.end()) &&
            sizeof(header) + sizeof(offset) + offset.back() == std::uint64_t(size));
    bytes.resize(offset.back());
    in.read(reinterpret_cast<char*>(bytes.data()), bytes.size());
}

void Record::unpack(Frame& frame, unsigned key) const {
    unsigned i = offset[key], end = offset[key + 1];
    auto get = [&]() {
        require(i < end);
        return unsigned(bytes[i++]);
    };
    // One byte describes a short run of zeroes and a small signed
    // coefficient. Nibble 15 escapes to a longer run or value.
    unsigned pos = 0;
    while (i < end) {
        const auto tag = get();
        unsigned run = tag >> 4, v = tag & 15;
        if (run == 15) {
            unsigned extra = get();
            if (extra == 255) {
                const auto low = get();
                extra = low + (get() << 8);
            }
            run += extra;
        }
        pos += run;
        if (v == 15) {
            v = get();
            if (v == 255) {
                const auto low = get();
                v = low + (get() << 8);
            }
        }
        require(v && pos < count * (block + 1) * 3);
        const int signedValue = v % 2 ? -int((v + 1) / 2) : int(v / 2);
        frame[pos / 3 / (block + 1)][pos / 3 % (block + 1)][pos % 3] = float(signedValue) * recordStep;
        ++pos;
    }
}

std::shared_ptr<const Record::Frame> Record::read(unsigned t, bool right) {
    require(t < frames);
    const unsigned key = t + (right ? frames : 0);
    const unsigned h = std::min(block, 1u << std::countr_zero(t | block));
    auto& item = cache[std::countr_zero(h)][(t / (h == block ? h : 2 * h)) % 4];
    if (item.data && item.key == key)
        return item.data;
    auto f = std::make_shared<Frame>();
    unpack(*f, key);
    for (unsigned k = block / 2; k; k /= 2)
        for (unsigned j = k; j < block; j += 2 * k) {
            auto [a, b, c, d] = around(j, k, block);
            for (auto& row : *f)
                row[j] += cubic(row[a], row[b], row[c], row[d]);
        }
    if (h < block) {
        auto [w, x, y, z] = around(t, h, frames - 1);
        auto a = read(w, right), b = read(x, right), c = read(y, right), d = read(z, right);
        for (unsigned i = 0; i < count; ++i)
            for (unsigned j = 0; j < block; ++j)
                (*f)[i][j] += cubic((*a)[i][j], (*b)[i][j], (*c)[i][j], (*d)[i][j]);
    }
    item = {key, f};
    return f;
}
} // namespace hmh::hair
