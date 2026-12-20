#include "trace.hpp"
#include <limits>
#include <numbers>
#include <stdexcept>

namespace hmh::gi {
static_assert(transport::order == 2);
namespace {
using Matrix = glm::dmat3;
using Vector = glm::dvec3;
using Terms = std::array<double, 9>;
Terms basis(Vector d) {
    return {1, d.x, d.y, d.z, d.x * d.y, d.y * d.z, d.z * d.x, d.x * d.x - d.y * d.y, 3 * d.z * d.z - 1};
}

// Test the minimum on the entire sphere, including directions between rays.
// For |x|=1, c+2b·x+x'Ax = c-lambda+2b·x+x'(A+lambda I)x.
// Maximise the unconstrained lower bound where the shifted matrix is
// positive definite. Its derivative is |inverse(A+lambda I)b|²-1.
// A has zero trace so the optimum cannot be below 0. Stop at c.
bool positive(const Probe& probe, int channel, double band) {
    const auto get = [&](int i) { return double(probe[i][channel]); };
    const double c = get(0);
    const Vector b = Vector(get(1), get(2), get(3)) * (band * .5);
    const double xy = get(4) * .5, yz = get(5) * .5, zx = get(6) * .5;
    const double r = get(7), s = get(8);
    const Matrix a = Matrix(r - s, xy, zx, xy, -r - s, yz, zx, yz, 2 * s) * (band * band * band);
    if (c == 0)
        return a == Matrix(0) && b == Vector(0);
    double lo = 0, hi = c;
    for (int i = 0; i < std::numeric_limits<float>::digits; ++i) {
        const double mid = (lo + hi) / 2;
        const Matrix q = a + Matrix(mid);
        if (q[0][0] <= 0 || q[0][0] * q[1][1] <= q[0][1] * q[1][0] || glm::determinant(q) <= 0) {
            lo = mid;
            continue;
        }
        const Vector x = glm::inverse(q) * b;
        if (c - mid >= glm::dot(x, b))
            return true;
        if (glm::dot(x, x) > 1)
            lo = mid;
        else
            hi = mid;
    }
    return false;
}
} // namespace

vec3 evaluate(const Probe& p, vec3 n) {
    Vector sum{};
    const auto row = basis(n);
    for (unsigned k = 0; k < row.size(); ++k)
        sum += Vector(p[k]) * row[k];
    return vec3(sum);
}

float dering(Probe& p) {
    // Heat kernel exp(-l(l+1)t) has factors 1, w and w³. Increasing
    // diffusion preserves non-negativity, so the accepted range is nested.
    auto valid = [&](double w) {
        for (int i = 0; i < 3; ++i)
            if (!positive(p, i, w))
                return false;
        return true;
    };
    if (valid(1))
        return 1;
    float lo = 0, hi = 1;
    for (int i = 0; i < std::numeric_limits<float>::digits; ++i) {
        const float mid = (lo + hi) * .5f;
        if (valid(mid))
            lo = mid;
        else
            hi = mid;
    }
    for (unsigned k = 1; k < p.size(); ++k)
        p[k] *= k < 4 ? lo : lo * lo * lo;
    return lo;
}

Probe project(const Bundle& rays) {
    // Convolve each band with the clamped cosine. Normalisation constants
    // folded into the polynomial (Ramamoorthi and Hanrahan, 2001).
    constexpr Terms scale = {1, 2, 2, 2, 15. / 4, 15. / 4, 15. / 4, 15. / 16, 5. / 16};
    std::array<Vector, 9> sum{};
    for (const auto c : rays) {
        if (!glm::all(glm::greaterThanEqual(c, vec3(0))) || !glm::all(glm::lessThan(c, vec3(infinity))))
            throw std::invalid_argument("Invalid incident radiance");
        sum[0] += Vector(c);
    }
    const Vector mean = sum[0] / double(rays.size());
    // Remove the known constant part first. Fibonacci quadrature is
    // equal-area, but its odd moments are not exactly zero.
    for (unsigned i = 0; i < rays.size(); ++i) {
        const auto row = basis(directions()[i]);
        for (unsigned j = 1; j < row.size(); ++j)
            sum[j] += (Vector(rays[i]) - mean) * row[j];
    }
    Probe p;
    for (unsigned j = 0; j < p.size(); ++j)
        p[j] = vec3(sum[j] * (scale[j] * std::numbers::pi / rays.size()));
    dering(p);
    return p;
}
} // namespace hmh::gi
