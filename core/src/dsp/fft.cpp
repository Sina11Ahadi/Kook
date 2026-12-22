#include "kook/dsp/fft.hpp"

#include <cmath>
#include <utility>

namespace kook::dsp {

namespace {
constexpr double kPi = 3.14159265358979323846;
} // namespace

void fft(std::vector<Complex>& data, bool inverse) {
    const size_t n = data.size();
    if (n <= 1) return;

    // Bit-reversal permutation
    for (size_t i = 1, j = 0; i < n; ++i) {
        size_t bit = n >> 1;
        for (; j & bit; bit >>= 1) {
            j ^= bit;
        }
        j ^= bit;
        if (i < j) {
            std::swap(data[i], data[j]);
        }
    }

    const double sign = inverse ? 1.0 : -1.0;
    for (size_t len = 2; len <= n; len <<= 1) {
        const double ang = sign * 2.0 * kPi / static_cast<double>(len);
        const Complex wlen(std::cos(ang), std::sin(ang));
        for (size_t i = 0; i < n; i += len) {
            Complex w(1.0, 0.0);
            const size_t half = len >> 1;
            for (size_t j = 0; j < half; ++j) {
                const Complex u = data[i + j];
                const Complex v = data[i + j + half] * w;
                data[i + j] = u + v;
                data[i + j + half] = u - v;
                w *= wlen;
            }
        }
    }

    if (inverse) {
        const double invN = 1.0 / static_cast<double>(n);
        for (auto& x : data) {
            x *= invN;
        }
    }
}

std::vector<double> hannWindow(size_t n) {
    std::vector<double> w(n, 0.0);
    if (n <= 1) {
        if (n == 1) w[0] = 1.0;
        return w;
    }
    const double denom = static_cast<double>(n - 1);
    for (size_t i = 0; i < n; ++i) {
        w[i] = 0.5 * (1.0 - std::cos(2.0 * kPi * static_cast<double>(i) / denom));
    }
    return w;
}

} // namespace kook::dsp
