#pragma once

#include <complex>
#include <vector>

namespace kook::dsp {

using Complex = std::complex<double>;

// Iterative radix-2 Cooley-Tukey FFT. Size must be a power of 2.
void fft(std::vector<Complex>& data, bool inverse = false);

inline size_t nextPowerOfTwo(size_t n) {
    size_t p = 1;
    while (p < n) p <<= 1;
    return p;
}

// Compute Hann window coefficients of length N.
std::vector<double> hannWindow(size_t n);

} // namespace kook::dsp
