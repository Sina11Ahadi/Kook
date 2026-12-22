#pragma once

#include <cmath>
#include <iostream>
#include <sstream>
#include <string>

namespace kook::test {

struct Context {
    int failures = 0;
    int checks = 0;

    void fail(const char* file, int line, const std::string& msg) {
        ++failures;
        std::cerr << "[FAIL] " << file << ":" << line << ": " << msg << "\n";
    }
};

} // namespace kook::test

#define KOOK_CHECK(ctx, expr)                                                       \
    do {                                                                            \
        ++(ctx).checks;                                                             \
        if (!(expr)) {                                                              \
            (ctx).fail(__FILE__, __LINE__, "Expected true: " #expr);                \
        }                                                                           \
    } while (0)

#define KOOK_CHECK_EQ(ctx, a, b)                                                    \
    do {                                                                            \
        ++(ctx).checks;                                                             \
        auto _ka = (a);                                                             \
        auto _kb = (b);                                                             \
        if (!(_ka == _kb)) {                                                        \
            std::ostringstream _oss;                                                \
            _oss << "Expected " #a " == " #b " (got " << _ka << " vs " << _kb << ")"; \
            (ctx).fail(__FILE__, __LINE__, _oss.str());                             \
        }                                                                           \
    } while (0)

#define KOOK_CHECK_NEAR(ctx, a, b, tol)                                             \
    do {                                                                            \
        ++(ctx).checks;                                                             \
        double _ka = static_cast<double>(a);                                        \
        double _kb = static_cast<double>(b);                                        \
        double _kt = static_cast<double>(tol);                                      \
        if (std::fabs(_ka - _kb) > _kt) {                                           \
            std::ostringstream _oss;                                                \
            _oss << "Expected |" #a " - " #b "| <= " << _kt                         \
                 << " (got " << _ka << " vs " << _kb                                \
                 << ", diff " << std::fabs(_ka - _kb) << ")";                       \
            (ctx).fail(__FILE__, __LINE__, _oss.str());                             \
        }                                                                           \
    } while (0)
