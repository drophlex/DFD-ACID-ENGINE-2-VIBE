// DFD ACID ENGINE 2 · small maths without libc, shared by every build · GPL-3.0-or-later
#pragma once
#include <stdint.h>

namespace mizar {

// ------------------------------------------------------------------ small maths (no <cmath>: the WASM build has no libc)
static constexpr float PI = 3.14159265358979f, TAU = 6.28318530717959f;
inline float fabsf_(float x) { return x < 0 ? -x : x; }
inline float minf(float a, float b) { return a < b ? a : b; }
inline float maxf(float a, float b) { return a > b ? a : b; }
inline float clampf(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline int clampi(int x, int a, int b) { return x < a ? a : x > b ? b : x; }
inline float floorf_(float x) { int i = (int)x; return (float)(i - (x < (float)i)); }
inline double floord(double x) { long long i = (long long)x; return (double)(i - (x < (double)i)); }
inline float exp2f_(float x) {   // 2^x: the integer part into the exponent, 2^f on [-0.5, 0.5] by a 6th-order series (~1e-7)
  x = clampf(x, -60.f, 60.f); const float fi = floorf_(x + 0.5f), f = (x - fi) * 0.69314718f;
  const float p = 1.f + f * (1.f + f * (0.5f + f * (0.16666667f + f * (0.04166667f + f * (0.00833333f + f * 0.00138889f)))));
  union { float f; int32_t i; } u; u.i = ((int32_t)fi + 127) << 23; return p * u.f;
}
inline float log2f_(float x) {   // accurate to ~1e-6 octave: log2(m) = 2 atanh((m-1)/(m+1)) / ln 2
  if (x <= 0) return -60.f;
  union { float f; int32_t i; } u; u.f = x;
  const float e = (float)(((u.i >> 23) & 255) - 127); u.i = (u.i & 0x007FFFFF) | 0x3F800000;
  const float m = u.f, t = (m - 1.f) / (m + 1.f), t2 = t * t;
  return e + 2.8853900818f * t * (1.f + t2 * (0.3333333f + t2 * (0.2f + t2 * (0.1428571f + t2 * 0.1111111f))));
}
inline float expf_(float x) { return exp2f_(x * 1.44269504f); }
inline float powf_(float a, float b) { return a <= 0 ? 0 : exp2f_(b * log2f_(a)); }
inline float sinf_(float x) {   // radians, any range
  x = x * 0.15915494f; x -= floorf_(x + 0.5f); float y = x * (8.f - 16.f * fabsf_(x)); return y * (0.776f + 0.224f * fabsf_(y));
}
inline float tanhf_(float x) { if (x > 4.5f) return 1.f; if (x < -4.5f) return -1.f; float x2 = x * x; return x * (27.f + x2) / (27.f + 9.f * x2); }
inline float sqrtf_(float x) { if (x <= 0) return 0; float r = x > 1 ? x : 1; for (int i = 0; i < 8; i++) r = 0.5f * (r + x / r); return r; }
inline float dbToGain(float db) { return exp2f_(db * 0.16609640f); }
inline float mtof(float n) { return 440.f * exp2f_((n - 69.f) / 12.f); }
inline float onepole(float hz, float sr) { return 1.f - expf_(-TAU * hz / sr); }
inline float polyblep(float t, float dt) {
  if (t < dt) { t /= dt; return t + t - t * t - 1.f; }
  if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
  return 0.f;
}
struct Rng { uint32_t s = 0x9E3779B9u; uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; } float uni() { return (next() >> 8) * (1.f / 16777216.f); } float bi() { return uni() * 2.f - 1.f; } };
inline uint32_t hash3(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15; return h; }
}
