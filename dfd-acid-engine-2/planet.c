/* SPDX-License-Identifier: GPL-3.0-or-later
 * DFD ACID ENGINE 2 · the planet, drawn by hand into a 565 picture: no GPU on the VIBE.
 *
 * The ground (heights, their slopes, bright and dark regions) is computed once. A "disc" remembers, for every pixel of one
 * planet on one picture, where on the ground it looks and how the light falls – so a frame is one look-up and a few
 * multiplications per pixel. The rocks are not simulated: where a rock is follows from the song position alone, so it
 * always arrives with its note. Impacts come from the notes that really sounded.
 */
#include "vibe.h"
#include "vibe_dsp.h"
#include "vibe_gfx.h"
#include "engine.h"
#include "planet.h"

#define TW 1024
#define TH 512
typedef struct { uint8_t h, al; int8_t sx, sy; } texel;
static texel T0[TW * TH], T1[TW * TH / 4];
typedef struct { uint16_t lon, lat; int8_t le, lk; uint8_t lz, fr; } look;            /* inside: fr = rim light, lz = sun */
typedef struct { look *px; int cap, x0, y0, w, h; float cx, cy, R; int small; } disc;
static look L0[300 * 200], L1[600 * 300];
static disc D[2];

static uint32_t h32(uint32_t a, uint32_t b, uint32_t c) { uint32_t h = a * 374761393u + b * 668265263u + c * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static float h01(uint32_t a, uint32_t b, uint32_t c) { return (float)(h32(a, b, c) >> 8) * (1.0f / 16777216.0f); }
static float fl(float x) { float i = (float)(int)x; return i > x ? i - 1 : i; }
static float vn(float x, float y, float z)
{
  float ix = fl(x), iy = fl(y), iz = fl(z), fx = x - ix, fy = y - iy, fz = z - iz; uint32_t a = (uint32_t)(int)ix, b = (uint32_t)(int)iy, c = (uint32_t)(int)iz;
  fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
#define Q(i, j, k) h01(a + i, b + j, c + k)
  float p = Q(0,0,0) + (Q(1,0,0) - Q(0,0,0)) * fx, q = Q(0,1,0) + (Q(1,1,0) - Q(0,1,0)) * fx, r = Q(0,0,1) + (Q(1,0,1) - Q(0,0,1)) * fx, s = Q(0,1,1) + (Q(1,1,1) - Q(0,1,1)) * fx;
#undef Q
  p += (q - p) * fy; r += (s - r) * fy; return p + (r - p) * fz;
}
/* craters: laid out one by one, each only touches the texels it covers */
static float HF[TW * TH];
static void crater(float lon, float lat, float r, float deep)
{
  float cx = lon * TW, cy = lat * TH, cl = vd_sin(lat * 0.5f); if (cl < 0.12f) cl = 0.12f;                 /* lat 0..1 pole to pole */
  float ry = r * TH / VD_PI, rx = ry / cl; int y0 = (int)(cy - ry * 1.5f), y1 = (int)(cy + ry * 1.5f), x0 = (int)(cx - rx * 1.5f), x1 = (int)(cx + rx * 1.5f);
  if (y0 < 0) y0 = 0; if (y1 >= TH) y1 = TH - 1; if (x1 - x0 >= TW) x1 = x0 + TW - 1;
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
    float dx = ((float)x - cx) / rx, dy = ((float)y - cy) / ry, e = vd_sqrt(dx * dx + dy * dy); if (e >= 1.45f) continue;
    float v; if (e < 1) { float k = (e - 0.72f) / 0.28f; k = vd_clamp(k, 0, 1); k = k * k * (3 - 2 * k); v = (e * e - 1) * 0.75f + k * 0.62f; } else { float k = (1.45f - e) / 0.45f; v = 0.62f * k * k; }
    HF[y * TW + (x & (TW - 1))] += v * deep;
  }
}
static void ground(void)
{
  for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
    float a = (float)x / TW, b = ((float)y + 0.5f) / TH, s = vd_sin(b * 0.5f), dx = s * vd_sin(a + 0.25f), dy = vd_sin(b * 0.5f + 0.25f), dz = s * vd_sin(a);
    float f = 0, m = 0.5f, px = dx * 2.1f + 14, py = dy * 2.1f + 14, pz = dz * 2.1f + 14;
    for (int i = 0; i < 6; i++) { float k = vn(px, py, pz); f += m * (i < 3 ? k : 1 - vd_absf(k * 2 - 1)); px = px * 2.03f + 1.7f; py = py * 2.03f + 9.2f; pz = pz * 2.03f + 3.1f; m *= 0.5f; }
    HF[y * TW + x] = 0.12f + f * 0.62f;
    T0[y * TW + x].al = (uint8_t)(255 * vd_clamp(vn(dx * 3.4f + 20, dy * 3.4f + 20, dz * 3.4f + 20) * 0.6f + vn(dx * 9 + 13, dy * 9 + 13, dz * 9 + 13) * 0.4f, 0, 1));
  }
  for (uint32_t i = 0; i < 340; i++) {
    float u = h01(i, 3, 1), z = h01(i, 5, 2) * 2 - 1, k = h01(i, 7, 3), r = i < 14 ? 0.13f + 0.13f * k : i < 90 ? 0.05f + 0.06f * k : 0.018f + 0.03f * k;
    float lat = 0.5f + z * (0.32f + 0.18f * z * z);                                                          /* close to an even spread */
    crater(u, vd_clamp(lat, 0.03f, 0.97f), r, i < 14 ? 0.20f : i < 90 ? 0.13f : 0.07f);
  }
  for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
    texel *t = &T0[y * TW + x]; float h = HF[y * TW + x];
    float gx = HF[y * TW + ((x + 1) & (TW - 1))] - HF[y * TW + ((x - 1) & (TW - 1))], gy = HF[(y ? y - 1 : 0) * TW + x] - HF[(y < TH - 1 ? y + 1 : y) * TW + x], cl = vd_maxf(0.14f, vd_sin(((float)y + 0.5f) / TH * 0.5f));
    t->h = (uint8_t)(255 * vd_clamp(h, 0, 1)); t->sx = (int8_t)vd_clamp(gx / cl * 520, -127, 127); t->sy = (int8_t)vd_clamp(gy * 520, -127, 127);
  }
  for (int y = 0; y < TH / 2; y++) for (int x = 0; x < TW / 2; x++) {
    const texel *a = &T0[y * 2 * TW + x * 2], *b = a + TW; texel *t = &T1[y * TW / 2 + x];
    t->h = (uint8_t)((a[0].h + a[1].h + b[0].h + b[1].h) / 4); t->al = (uint8_t)((a[0].al + a[1].al + b[0].al + b[1].al) / 4);
    t->sx = (int8_t)((a[0].sx + a[1].sx + b[0].sx + b[1].sx) / 4); t->sy = (int8_t)((a[0].sy + a[1].sy + b[0].sy + b[1].sy) / 4);
  }
}
/* angles without libm: good to a fraction of a texel */
static float at2(float y, float x)   /* in turns, 0..1 */
{
  float ax = vd_absf(x), ay = vd_absf(y), m = vd_maxf(ax, ay); if (m < 1e-9f) return 0;
  float a = vd_minf(ax, ay) / m, s = a * a, r = ((((-0.0117191f * s + 0.0438425f) * s - 0.1059405f) * s + 0.1943393f) * s - 0.3326756f) * s * a + a * 0.9999793f;
  if (ay > ax) r = VD_PI / 2 - r; if (x < 0) r = VD_PI - r; if (y < 0) r = -r; r *= 1 / VD_TAU; return r < 0 ? r + 1 : r;
}
#define CT 0.94f
#define SN 0.34f
#define LX 0.633f
#define LY 0.674f
#define LZ 0.380f
static void disc_make(disc *d, look *buf, int cap, float cx, float cy, float R, int w, int h, int small)
{
  d->px = buf; d->cx = cx; d->cy = cy; d->R = R; d->small = small; float m = R * 1.32f;
  int x0 = (int)(cx - m), x1 = (int)(cx + m), y0 = (int)(cy - m), y1 = (int)(cy + m); if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > w) x1 = w; if (y1 > h) y1 = h;
  d->x0 = x0; d->y0 = y0; d->w = x1 - x0; d->h = y1 - y0; while (d->w * d->h > cap) d->h--;
  for (int y = 0; y < d->h; y++) for (int x = 0; x < d->w; x++) {
    look *q = &buf[y * d->w + x]; float nx = ((float)(x + x0) + 0.5f - cx) / R, ny = (cy - (float)(y + y0) - 0.5f) / R, r2 = nx * nx + ny * ny;
    if (r2 >= 1) { float r = vd_sqrt(r2), rim = r - 1, lit = vd_clamp((nx * LX + ny * LY) / r * 1.1f + 0.22f, 0, 1); q->lat = 0xFFFF; q->lon = (uint16_t)(255 * vd_exp2(-rim * 13)); q->lz = (uint8_t)(255 * vd_exp2(-rim * 21) * lit); q->fr = 0; continue; }
    float nz = vd_sqrt(1 - r2), px = nx * CT + ny * SN, py = -nx * SN + ny * CT, pz = nz, cl = vd_maxf(0.12f, vd_sqrt(1 - py * py));
    float lon = at2(px, pz), ex = pz / cl, ez = -px / cl;                                                  /* E = (ex, 0, ez), K = P x E */
    float kx = py * ez, ky = pz * ex - px * ez, kz = -py * ex;
    /* back to the picture's axes for the light */
    float Ex = ex * CT, Ey = ex * SN, Ez = ez, Kx = kx * CT - ky * SN, Ky = kx * SN + ky * CT, Kz = kz;
    q->lon = (uint16_t)(lon * 65535.0f); { float c = vd_sqrt(1 - py * py); float th = at2(c, py) * 2; q->lat = (uint16_t)(vd_clamp(th, 0, 0.9999f) * 65000.0f); }
    q->le = (int8_t)(127 * vd_clamp(Ex * LX + Ey * LY + Ez * LZ, -1, 1)); q->lk = (int8_t)(127 * vd_clamp(-(Kx * LX + Ky * LY + Kz * LZ), -1, 1));
    q->lz = (uint8_t)(255 * vd_clamp((nx * LX + ny * LY + nz * LZ + 0.12f) / 1.12f, 0, 1)); { float f = 1 - nz; q->fr = (uint8_t)(255 * f * f * f); }
  }
}

/* ---------------------------------------------------------------------------------------------- what moves */
#define NHIT 14
#define NBIT 150
typedef struct { float x, y, z, t, s; int v; } hit_t;
typedef struct { float x, y, vx, vy, t, l, s; int v; } bit_t;
typedef struct { float x, y, z, t, s; int v; } wave_t;
static hit_t hit[NHIT]; static bit_t bit[NBIT]; static wave_t wave[10];
static float rot, e2[2], shake, now_t, last_t = -1;
static uint32_t rn = 77;
static float rf(float a, float b) { rn ^= rn << 13; rn ^= rn >> 17; rn ^= rn << 5; return a + (b - a) * (float)(rn >> 8) * (1.0f / 16777216.0f); }
static const uint32_t VC[2] = { 0xFF3D00, 0x8CC8E2 };

void planet_init(void)
{
  ground();
  disc_make(&D[0], L0, 300 * 200, 340, 142, 98, 480, 200, 1);
  disc_make(&D[1], L1, 600 * 300, 640, 176, 168, 960, 236, 0);
  for (int i = 0; i < NHIT; i++) hit[i].t = 99;
  for (int i = 0; i < NBIT; i++) bit[i].t = 99;
  for (int i = 0; i < 10; i++) wave[i].t = 99;
}
static void spot(int v, int note, uint32_t key, float *x, float *y)   /* where a note lands: higher is higher, A left, B right */
{
  float k = vd_clamp((float)(note - 28) / 48.0f, 0, 1), h = h01(key, (uint32_t)v + 5, 9); *y = -0.08f + k * 0.86f;
  *x = (v ? 1.0f : -1.0f) * (0.05f + 0.60f * h) * vd_sqrt(vd_maxf(0.05f, 1 - *y * *y));
}
void planet_note(int v, int note, int acc, int k)   /* a note sounded: here it hits */
{
  static int nh, nb, nw; float x, y; spot(v, note, (uint32_t)k, &x, &y); float s = acc ? 1.7f : 1.0f, z = vd_sqrt(vd_maxf(0.02f, 1 - x * x - y * y));
  float px = x * CT + y * SN, py = -x * SN + y * CT, a = at2(px, z) + rot, cl = vd_sqrt(vd_maxf(0, 1 - py * py));
  hit_t *h = &hit[nh = (nh + 1) % NHIT]; h->x = cl * vd_sin(a); h->y = py; h->z = cl * vd_sin(a + 0.25f); h->t = 0; h->s = s; h->v = v;
  wave_t *w = &wave[nw = (nw + 1) % 10]; w->x = x; w->y = y; w->z = z; w->t = 0; w->s = s; w->v = v;
  for (int i = 0; i < (acc ? 16 : 9); i++) { bit_t *b = &bit[nb = (nb + 1) % NBIT]; float sp = rf(0.25f, 1.15f) * s, q = rf(0, 1), m = rf(0.1f, 0.6f);
    b->x = x; b->y = y; b->vx = x * sp * 0.9f + vd_sin(q + 0.25f) * m; b->vy = y * sp * 0.9f + vd_sin(q) * m + 0.12f; b->t = 0; b->l = rf(0.4f, 1.3f); b->s = rf(1, 2.8f); b->v = v; }
  if (acc) shake = 1;
}
void planet_move(float t)
{
  float dt = last_t < 0 ? 0 : t - last_t; if (dt <= 0 && last_t >= 0) return; last_t = t; now_t = t; if (dt > 0.1f) dt = 0.1f;
  float spin = E2T.playing ? E2T.bpm / 60.0f / 64.0f : 0; rot += (0.0072f + spin) * dt; if (rot >= 1) rot -= 1;
  for (int v = 0; v < 2; v++) { float g = vd_minf(1, E2T.level[v] * 3.4f); e2[v] += (g - e2[v]) * vd_minf(1, dt * (g > e2[v] ? 26 : 5)); }
  shake -= shake * vd_minf(1, dt * 9);
  for (int i = 0; i < NHIT; i++) hit[i].t += dt;
  for (int i = 0; i < 10; i++) wave[i].t += dt;
  for (int i = 0; i < NBIT; i++) { bit_t *b = &bit[i]; if (b->t > b->l) continue; b->t += dt; float r = vd_sqrt(b->x * b->x + b->y * b->y) + 1e-3f; b->vx -= b->x / r * 1.05f * dt; b->vy -= b->y / r * 1.05f * dt; b->x += b->vx * dt; b->y += b->vy * dt; }
}

/* ---------------------------------------------------------------------------------------------- the picture */
static uint16_t *F; static int FW, FH;
static inline uint16_t pack(int r, int g, int b) { return (uint16_t)(((r > 255 ? 255 : r) >> 3 << 11) | ((g > 255 ? 255 : g) >> 2 << 5) | ((b > 255 ? 255 : b) >> 3)); }
static void glow(float cx, float cy, float rx, float ry, uint32_t c, float a)   /* light, added */
{
  int x0 = (int)(cx - rx), x1 = (int)(cx + rx) + 1, y0 = (int)(cy - ry), y1 = (int)(cy + ry) + 1; if (x0 < 0) x0 = 0; if (y0 < 0) y0 = 0; if (x1 > FW) x1 = FW; if (y1 > FH) y1 = FH; if (a <= 0.01f || rx < 0.5f || ry < 0.5f) return;
  float cr = (float)(c >> 16), cg = (float)((c >> 8) & 255), cb = (float)(c & 255), ix = 1 / rx, iy = 1 / ry;
  for (int y = y0; y < y1; y++) { float dy = ((float)y + 0.5f - cy) * iy; uint16_t *p = F + y * FW; for (int x = x0; x < x1; x++) { float dx = ((float)x + 0.5f - cx) * ix, d = 1 - dx * dx - dy * dy; if (d <= 0) continue; d *= d * a; uint16_t o = p[x];
    p[x] = pack((o >> 11 << 3) + (int)(cr * d), ((o >> 5 & 63) << 2) + (int)(cg * d), ((o & 31) << 3) + (int)(cb * d)); } }
}
static void rock(float x, float y, float s, float a, uint32_t key)
{
  float px[7], py[7]; for (int k = 0; k < 2; k++) { float ox = k ? -s * 0.10f : s * 0.16f, oy = k ? s * 0.12f : -s * 0.18f, q = k ? 0.92f : 1; uint32_t c = k ? 0x3A3D40 : 0xD6DADD;
    for (int i = 0; i < 7; i++) { float r = (0.72f + 0.42f * h01(key, (uint32_t)i, 3)) * s * q, g = a + (float)i / 7; px[i] = x + ox + vd_sin(g + 0.25f) * r; py[i] = y + oy + vd_sin(g) * r; }
    for (int i = 1; i < 6; i++) vg_tri(px[0], py[0], px[i], py[i], px[i + 1], py[i + 1], c); }
}
static const uint8_t BAY[16] = { 0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5 };

void planet_draw(uint16_t *fb, int W, int H, int big, int hgt, const pat2 *P, const float *pv)
{
  F = fb; FW = W; FH = H; const disc *d = &D[big]; float R = d->R, sc = big ? 1.7f : 1;
  float cx = d->cx, cy = d->cy; int ox = (int)(vd_sin(now_t * 23) * shake * 2.4f), oy = (int)(vd_sin(now_t * 31) * shake * 2.4f);
  uint16_t bg = VIBE_HEX(0x070809); for (int i = 0; i < W * hgt; i++) fb[i] = bg;
  for (uint32_t i = 0; i < (big ? 210u : 90u); i++) { int x = (int)(h01(i, 1, 4) * (float)W), y = (int)(h01(i, 2, 4) * (float)hgt); float b = h01(i, 3, 4); b = 0.18f + 0.75f * b * b * b; if (i % 9 == 0) b *= 0.7f + 0.3f * vd_sin(now_t * 0.3f + h01(i, 5, 4)); int g = (int)(230 * b); fb[y * W + x] = pack(g, g, g + 8); if (i % 23 == 0 && x + 1 < W) fb[y * W + x + 1] = pack(g / 2, g / 2, g / 2); }
  /* the ground */
  const texel *tx = d->small ? T1 : T0; int tw = d->small ? TW / 2 : TW, sh = d->small ? 7 : 6, th = d->small ? TH / 2 : TH; uint32_t ro = (uint32_t)(rot * 65536.0f);
  float A = e2[0], B = e2[1]; int lava = (int)(256 * (A * 1.9f + 0.02f)), rA = (int)(256 * A), rB = (int)(256 * B);
  for (int y = 0; y < d->h; y++) {
    int Y = y + d->y0 + oy; if (Y < 0 || Y >= hgt) continue; const look *q = d->px + y * d->w; uint16_t *o = fb + Y * W + d->x0 + ox;
    for (int x = 0; x < d->w; x++, q++) {
      if (d->x0 + ox + x >= W || d->x0 + ox + x < 0) continue; int di = BAY[(Y & 3) * 4 + (x & 3)] >> 1;
      if (q->lat == 0xFFFF) { int h = q->lon, s = q->lz; if (h < 6 && s < 6) continue; uint16_t p = o[x];
        o[x] = pack((p >> 11 << 3) + (s * 100 >> 8) + (h * rA >> 9) + (h * rB >> 11) + di, ((p >> 5 & 63) << 2) + (s * 108 >> 8) + (h * rA >> 11) + (h * rB >> 10) + (di >> 1), ((p & 31) << 3) + (s * 116 >> 8) + (h * rB >> 9) + di); continue; }
      const texel *t = &tx[(((uint32_t)q->lat * (uint32_t)th) >> 16) * (uint32_t)tw + (((uint32_t)q->lon + ro) & 0xFFFF) / (65536u / (uint32_t)tw)];
      int li = q->lz * 2 - ((t->sx * q->le + t->sy * q->lk) >> 5); if (li < 0) li = 0; if (li > 620) li = 620; li = li * (q->lz + 24) >> 8;    /* night stays night */
      int al = (90 + (t->h * 120 >> 8)) * (160 + (t->al >> 1)) >> 8; int g = li * al >> 8;
      int f = q->fr, r = g + 6, gg = g + 7, b = g + (g >> 5) + 8; r += (f * 30 >> 8) + (f * rA >> 9); gg += (f * 34 >> 8) + (f * rA >> 11) + (f * rB >> 10); b += (f * 38 >> 8) + (f * rB >> 9);
      if (t->h < 84) { int w = (84 - t->h) * lava >> 6; r += w; gg += w >> 2; }
      o[x] = pack(r + di, gg + (di >> 1), b + di);
    }
  }
  (void)sh; cx += (float)ox; cy += (float)oy;
  /* craters that still burn: they turn with the ground */
  for (int i = 0; i < NHIT; i++) { const hit_t *h = &hit[i]; if (h->t > 5) continue; float s0 = vd_sin(rot), c0 = vd_sin(rot + 0.25f), x = h->x * c0 - h->z * s0, z = h->x * s0 + h->z * c0; if (z < 0.05f) continue;
    float X = x * CT - h->y * SN, Y = x * SN + h->y * CT, em = vd_exp2(-h->t * 1.7f), r = R * 0.16f * h->s; glow(cx + X * R, cy - Y * R, r * (0.35f + 0.65f * z), r, VC[h->v], em * 1.5f); glow(cx + X * R, cy - Y * R, r * 0.42f * (0.35f + 0.65f * z), r * 0.42f, 0xFFF0DC, em * em * 1.6f); }
  /* the two lines as a dial round the planet: A outside, B inside */
  int slot = E2T.slot & 7; for (int v = 0; v < 2; v++) { const line2 *L = &P[slot].l[v]; float r = R * (v ? 1.11f : 1.21f); int n = L->len; if (pv[v * NVP + P_MUTE] > 0.5f) continue;
    for (int i = 0; i < n; i++) { const step2 *s = &L->s[i]; int on = s->flags & S_ON, cu = E2T.playing && E2T.now[v] == i; float a = (float)i / (float)n - 0.25f, c = vd_sin(a + 0.25f), q = vd_sin(a), l = (on ? (s->flags & S_ACC ? 9.0f : 5.5f) : 2.0f) * sc + (cu ? 4 * sc : 0);
      if (cy + q * (r + l) >= (float)hgt - 1) continue; vg_line(cx + c * r, cy + q * r, cx + c * (r + l), cy + q * (r + l), (cu ? 2.6f : on ? 1.8f : 1.0f) * (big ? 1.3f : 1), cu ? 0xFFFFFF : on ? VC[v] : 0x55595C); } }
  /* rocks: thrown a beat ahead, from where the song is now */
  if (E2T.playing) for (int v = 0; v < 2; v++) { if (pv[v * NVP + P_MUTE] > 0.5f || E2T.now[v] < 0) continue; const line2 *L = &P[slot].l[v]; static const float RT[3] = { 0.5f, 1, 2 };
    float rt = RT[L->rate > 2 ? 1 : L->rate], bpm = vd_maxf(40, E2T.bpm), fly = vd_clamp(96.0f / bpm, 0.42f, 1.1f), rel = E2T.rel * rt, base = fl(rel + 1e-3f), sw = pv[Q_SWING] * 0.5f; int k0 = E2T.k[v], ib = (int)base;
    for (int j = 1; j < 14; j++) { float at = base + (float)j + (((ib + j) & 1) ? sw : 0), sec = (at - rel) / rt * 15.0f / bpm; if (sec > fly) break; if (sec < 0) continue; int k = k0 + j; const step2 *s = &L->s[((E2T.now[v] + j) % L->len + L->len) % L->len]; if (!(s->flags & S_ON) || (s->flags & S_TIE)) continue;
      int note = s->note + (int)pv[Q_TRANSP]; float tx_, ty; spot(v, note, (uint32_t)k, &tx_, &ty); float u = 1 - sec / fly, e = u * (0.55f + 0.45f * u), sx = (v ? 1.0f : -1.0f) * (1.7f + 0.8f * h01((uint32_t)k, 11, (uint32_t)v)), sy = 0.9f + 0.9f * h01((uint32_t)k, 12, (uint32_t)v), gz = s->flags & S_SLIDE ? vd_sin(e * 0.5f) * 0.2f : 0;
      float x = sx + (tx_ - sx) * e + (v ? gz : -gz), y = sy + (ty - sy) * e + gz, X = cx + x * R, Y = cy - y * R, size = (1.9f - e * 0.9f) * (s->flags & S_ACC ? 1.7f : 1) * R * 0.034f, dx = tx_ - sx, dy = -(ty - sy), m = vd_sqrt(dx * dx + dy * dy) + 1e-3f, tl = R * 0.36f * e;
      for (int q = 1; q <= 6; q++) { float w = (float)q / 6; glow(X - dx / m * tl * w, Y - dy / m * tl * w, size * (1.5f - w), size * (1.5f - w), VC[v], (1 - w) * 0.85f * e); }
      if (Y > -10 && Y < (float)hgt - 4) rock(X, Y, size, now_t * (h01((uint32_t)k, 13, 1) - 0.5f) * 1.6f, (uint32_t)k); } }
  /* shock waves lie on the ground */
  for (int i = 0; i < 10; i++) { const wave_t *w = &wave[i]; float l = 0.5f * w->s; if (w->t > l) continue; float u = w->t / l, r = R * (0.05f + 0.30f * w->s * (1 - (1 - u) * (1 - u))), X = cx + w->x * R, Y = cy - w->y * R, m = vd_sqrt(w->x * w->x + w->y * w->y) + 1e-3f, ux = w->x / m, uy = -w->y / m, q = vd_maxf(0.18f, w->z);
    if (u < 0.45f) { float f = 1 - u / 0.45f; glow(X, Y, R * 0.2f * w->s, R * 0.2f * w->s, VC[w->v], f); glow(X, Y, R * 0.09f * w->s, R * 0.09f * w->s, 0xFFF6E8, f * 1.6f); }
    int m_ = (int)(r * (big ? 0.9f : 1.3f)) + 12; if (m_ > 64) m_ = 64; float dot = ((1 - u) * 3 * w->s + 1.6f) * (big ? 1.7f : 1.1f), al = (1 - u) * 0.9f; for (int k = 0; k < m_; k++) { float a = (float)k / (float)m_, p = vd_sin(a) * r * q, t = vd_sin(a + 0.25f) * r, x = X + ux * p - uy * t, y = Y + uy * p + ux * t; if (y < (float)hgt - 2) glow(x, y, dot, dot, VC[w->v], al); } }
  /* what broke off */
  for (int i = 0; i < NBIT; i++) { const bit_t *b = &bit[i]; if (b->t > b->l) continue; float f = 1 - b->t / b->l; int s = (int)(b->s * (0.6f + f * 0.6f) * (big ? 1.4f : 1)) + 1, x = (int)(cx + b->x * R), y = (int)(cy - b->y * R); if (x < 0 || y < 0 || x + s >= W || y + s >= hgt) continue; vg_rect(x, y, s, s, b->t < 0.25f ? 0xFFF3E4 : vg_mix(0x141414, VC[b->v], vd_minf(1, f * 1.6f))); }
}
