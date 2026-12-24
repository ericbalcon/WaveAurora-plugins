#pragma once
// What JavaScript has and C++ has not: used by the translated engine.
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace wa
{
constexpr double PI_ = 3.141592653589793, LN2_ = 0.6931471805599453;

/** x | 0: cut to an integer, modulo 2^32; 0 for NaN and infinity. */
inline int i32 (double x) { return x > -9.0e15 && x < 9.0e15 ? (int) (uint32_t) (uint64_t) (int64_t) x : 0; }
inline int i32 (int x) { return x; }
/** Math.round: halves go up. */
inline double jsround (double x) { return std::floor (x + 0.5); }
/** a || b */
inline double orElse (double a, double b) { return a != 0 && a == a ? a : b; }

template <class T, size_t N> inline void fill (T (&a)[N], double v) { std::fill (a, a + N, (T) v); }
inline void fill (std::vector<float>& a, double v) { std::fill (a.begin(), a.end(), (float) v); }
} // namespace wa
