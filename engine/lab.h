// DFD ACID ENGINE 2 · sounds and ideas: the factory sounds and the line generator, the same on every platform. GPL-3.0-or-later
#pragma once
#include "mizar.h"
namespace mizar {
struct PV { uint8_t i; float v; };
struct Sound { const char* name; const char* group; PV p[18]; };
static const Sound SND[] = {
 {"Grey Bass","BASS",{{V_SAW,.8f},{V_SUB,.45f},{V_CUT,.40f},{V_RES,.28f},{V_ENV,.46f},{V_D,.44f},{V_S,.12f},{V_DRIVE,.2f},{V_LEVEL,0.51f}}},
 {"Square Root","BASS",{{V_SAW,0},{V_PULSE,.85f},{V_PW,.1f},{V_SUB,.5f},{V_CUT,.36f},{V_RES,.2f},{V_ENV,.4f},{V_D,.46f},{V_S,.2f},{V_LEVEL,0.39f}}},
 {"Rubber","BASS",{{V_SAW,.35f},{V_PULSE,.6f},{V_PWSRC,2},{V_PW,.7f},{V_SUB,.4f},{V_CUT,.34f},{V_RES,.5f},{V_ENV,.5f},{V_D,.38f},{V_S,0},{V_R,.12f},{V_LEVEL,0.65f}}},
 {"Silver Acid","BASS",{{V_SAW,.95f},{V_SUB,.12f},{V_CUT,.38f},{V_RES,.74f},{V_ENV,.5f},{V_D,.4f},{V_S,0},{V_ACC,.75f},{V_DRIVE,.42f},{V_PORTA,.34f},{V_LEVEL,0.59f}}},
 {"Square Acid","BASS",{{V_SAW,0},{V_PULSE,.9f},{V_PW,0},{V_SUB,0},{V_CUT,.36f},{V_RES,.78f},{V_ENV,.52f},{V_D,.37f},{V_S,0},{V_ACC,.8f},{V_DRIVE,.38f},{V_PORTA,.34f},{V_LEVEL,0.57f}}},
 {"Low Tide","BASS",{{V_SAW,.1f},{V_SUB,.95f},{V_SUBSHAPE,0},{V_CUT,.33f},{V_RES,.05f},{V_ENV,.22f},{V_D,.52f},{V_S,.55f},{V_R,.28f},{V_LEVEL,0.35f}}},
 {"Rolling","BASS",{{V_SAW,.85f},{V_SUB,.35f},{V_CUT,.42f},{V_RES,.34f},{V_ENV,.4f},{V_D,.3f},{V_S,0},{V_R,.12f},{V_KEYF,.2f},{V_LEVEL,0.55f}}},
 {"Wood","BASS",{{V_SAW,0},{V_PULSE,.7f},{V_PW,.6f},{V_SUB,.35f},{V_CUT,.44f},{V_RES,.15f},{V_ENV,.36f},{V_D,.24f},{V_S,0},{V_R,.1f},{V_LEVEL,0.56f}}},
 {"Growler","BASS",{{V_SAW,.7f},{V_PULSE,.5f},{V_PWSRC,0},{V_PW,.6f},{V_SUB,.6f},{V_SUBSHAPE,2},{V_CUT,.40f},{V_RES,.4f},{V_ENV,.35f},{V_D,.55f},{V_S,.4f},{V_FLFO,.25f},{V_LRATE,.62f},{V_DRIVE,.5f},{V_LEVEL,0.60f}}},
 {"Dub Weight","BASS",{{V_SAW,.3f},{V_SUB,.8f},{V_CUT,.30f},{V_RES,.1f},{V_ENV,.25f},{V_D,.6f},{V_S,.4f},{V_R,.35f},{V_PORTA,.4f},{V_LEVEL,0.38f}}},
 {"Glass Line","LEAD",{{V_SAW,.15f},{V_PULSE,.7f},{V_PW,.75f},{V_SUB,0},{V_CUT,.52f},{V_RES,.35f},{V_ENV,.34f},{V_D,.34f},{V_S,0},{V_R,.3f},{V_DLY,.35f},{V_REV,.25f},{V_LEVEL,0.63f}}},
 {"Pulse Width","LEAD",{{V_SAW,0},{V_PULSE,.85f},{V_PWSRC,0},{V_PW,.85f},{V_LRATE,.36f},{V_SUB,.2f},{V_CUT,.6f},{V_RES,.15f},{V_ENV,.2f},{V_D,.5f},{V_S,.6f},{V_R,.3f},{V_CHOR,.6f},{V_REV,.25f},{V_LEVEL,0.40f}}},
 {"Pluck","LEAD",{{V_SAW,.8f},{V_SUB,0},{V_CUT,.40f},{V_RES,.3f},{V_ENV,.52f},{V_D,.27f},{V_S,0},{V_R,.22f},{V_CHOR,.35f},{V_DLY,.4f},{V_REV,.2f},{V_LEVEL,0.65f}}},
 {"Solo Saw","LEAD",{{V_SAW,.8f},{V_PULSE,.25f},{V_SUB,.15f},{V_CUT,.62f},{V_RES,.2f},{V_ENV,.2f},{V_D,.6f},{V_S,.7f},{V_R,.28f},{V_PLFO,.13f},{V_LDELAY,.35f},{V_LRATE,.72f},{V_PORTA,.36f},{V_CHOR,.35f},{V_DLY,.25f},{V_LEVEL,0.58f}}},
 {"Whistle","LEAD",{{V_SAW,0},{V_SUB,0},{V_NOISE,.12f},{V_CUT,.5f},{V_RES,1},{V_ENV,0},{V_KEYF,1},{V_S,1},{V_A,.35f},{V_R,.35f},{V_PLFO,.12f},{V_LRATE,.7f},{V_LDELAY,.3f},{V_DLY,.35f},{V_REV,.45f},{V_LEVEL,0.56f}}},
 {"Hollow","LEAD",{{V_SAW,0},{V_PULSE,.8f},{V_PW,0},{V_SUB,.15f},{V_CUT,.5f},{V_RES,.1f},{V_ENV,.22f},{V_A,.25f},{V_D,.5f},{V_S,.5f},{V_R,.4f},{V_CHOR,.7f},{V_REV,.4f},{V_LEVEL,0.37f}}},
 {"Dub Stab","STAB",{{V_SAW,.7f},{V_PULSE,.4f},{V_SUB,0},{V_CUT,.46f},{V_RES,.4f},{V_ENV,.3f},{V_D,.32f},{V_S,0},{V_R,.3f},{V_CHOR,.8f},{V_DLY,.7f},{V_REV,.4f},{V_LEVEL,0.88f}}},
 {"Filter Disco","STAB",{{V_SAW,.9f},{V_PULSE,.3f},{V_SUB,.1f},{V_CUT,.44f},{V_RES,.42f},{V_ENV,.4f},{V_D,.36f},{V_S,.2f},{V_CHOR,.75f},{V_FLFO,.15f},{V_LRATE,.2f},{V_REV,.12f},{V_LEVEL,0.66f}}},
 {"Random Rain","SEQ",{{V_SAW,.5f},{V_PULSE,.3f},{V_SUB,0},{V_CUT,.48f},{V_RES,.6f},{V_ENV,.25f},{V_FLFO,.55f},{V_LSHAPE,3},{V_LRATE,.8f},{V_D,.28f},{V_S,0},{V_DLY,.45f},{V_REV,.35f},{V_LEVEL,1.00f}}},
 {"Bubble","SEQ",{{V_SAW,0},{V_PULSE,.4f},{V_SUB,.3f},{V_CUT,.42f},{V_RES,.88f},{V_ENV,.42f},{V_D,.2f},{V_S,0},{V_R,.14f},{V_DLY,.3f},{V_LEVEL,0.62f}}},
 {"Slow Star","PAD",{{V_SAW,.5f},{V_PULSE,.4f},{V_PWSRC,0},{V_PW,.6f},{V_SUB,.25f},{V_CUT,.44f},{V_RES,.2f},{V_ENV,.2f},{V_A,.68f},{V_D,.8f},{V_S,.7f},{V_R,.68f},{V_LRATE,.25f},{V_FLFO,.12f},{V_CHOR,.9f},{V_DLY,.25f},{V_REV,.7f},{V_LEVEL,0.61f}}},
 {"Zap Drum","PERC",{{V_SAW,0},{V_SUB,0},{V_NOISE,.05f},{V_CUT,.2f},{V_RES,1},{V_ENV,.75f},{V_KEYF,.2f},{V_D,.2f},{V_S,0},{V_R,.1f},{V_LEVEL,0.87f}}},
 {"Hiss Hat","PERC",{{V_SAW,0},{V_SUB,0},{V_NOISE,1},{V_CUT,.86f},{V_RES,.5f},{V_ENV,.1f},{V_KEYF,0},{V_D,.13f},{V_S,0},{V_R,.08f},{V_LEVEL,0.71f}}},
 {"Metal Tick","PERC",{{V_SAW,0},{V_PULSE,.5f},{V_PW,.95f},{V_RANGE,3},{V_SUB,0},{V_NOISE,.3f},{V_CUT,.72f},{V_RES,.6f},{V_ENV,.2f},{V_D,.12f},{V_S,0},{V_R,.1f},{V_DLY,.3f},{V_LEVEL,0.66f}}},
};
static constexpr int NSND = sizeof(SND) / sizeof(SND[0]);
inline void applySound(float* p, int voice, int n) {   // p = the parameter list; pan, mute and range stay the player's
  const Sound& s = SND[clampi(n, 0, NSND - 1)]; float* P = p + voice * NV; const int rg = (int)P[V_RANGE]; const float pan = P[V_PAN], mute = P[V_MUTE];
  for (int i = 0; i < NV; i++) P[i] = VD[i].def;
  P[V_RANGE] = (float)(voice ? 2 : 1); (void)rg; P[V_PAN] = pan; P[V_MUTE] = mute; bool any = false;
  for (const PV& e : s.p) { if (e.i == 0 && any) { if (e.v == 0) break; } any = true; P[e.i] = e.v; }
}
static const char* const SCALE_NAME[] = {"Minor","Dorian","Phrygian","Major","Mixolydian","Harmonic minor","Minor pentatonic","Blues"};
static const uint8_t SCALE[8][8] = {{7,0,2,3,5,7,8,10},{7,0,2,3,5,7,9,10},{7,0,1,3,5,7,8,10},{7,0,2,4,5,7,9,11},{7,0,2,4,5,7,9,10},{7,0,2,3,5,7,8,11},{5,0,3,5,7,10,0,0},{6,0,3,5,6,7,10,0}};
inline int degree(int sc, int d) { const uint8_t* s = SCALE[sc & 7]; const int n = s[0]; int o = 0; while (d < 0) { d += n; o--; } while (d >= n) { d -= n; o++; } return o * 12 + s[1 + d]; }
inline int third(int sc) { return sc == 6 || sc == 7 ? 1 : 2; } inline int fifth(int sc) { return sc == 6 ? 3 : 4; } inline int seventh(int sc) { return sc == 6 ? 4 : sc == 7 ? 5 : 6; }
struct Style { const char* name; int bpm, snd1, snd2; uint16_t m1[4], m2[4]; uint8_t slide, acc, oct, g1, g2, len2, walk; float swing, pump; };
// rhythms read left to right: the first step is the highest bit
static const Style STY[] = {
 {"House",124,0,17,{0xA2A4,0x9292,0x2A2A,0xB2A2},{0x2492,0x0A24,0x4848,0x2222},8,22,30,55,45,16,2,.18f,.35f},
 {"Rolling",132,6,10,{0x7777,0x7777,0x7767,0x3777},{0x1111,0x2488,0x0910,0x4924},0,15,14,50,40,12,0,0,.25f},
 {"Acid",128,3,21,{0xEDB6,0xF6DB,0xBBEE,0xDEF7},{0x0808,0x0208,0x8020,0x0221},38,34,34,58,30,16,1,0,0},
 {"Electro",126,1,12,{0x9264,0xB242,0x9A50,0xA2C8},{0x2212,0x0452,0x4484,0x1122},14,26,28,45,40,16,1,0,0},
 {"Disco filter",122,2,17,{0xAAAA,0xA2AA,0xB6B2,0xAEA2},{0x9240,0x4A20,0x2525,0x9024},10,24,55,60,55,16,2,.12f,.55f},
 {"Detroit",127,7,11,{0x9224,0xA494,0x8A92,0x9448},{0x9249,0x4924,0x2491,0x5252},12,20,20,50,65,12,2,.1f,.1f},
 {"Dub",116,9,16,{0x8820,0x9080,0xA010,0x8240},{0x2020,0x0208,0x2002,0x0820},22,12,10,72,30,16,1,.16f,.1f},
 {"Broken",140,8,18,{0x9142,0xA04A,0x9414,0x8952},{0x5D6B,0x36DA,0x6B5D,0xDB6D},20,30,30,55,40,14,3,.1f,0},
 {"Industrial",118,4,23,{0xFBBB,0xDDDD,0xEEBA,0xBABE},{0x2828,0x0A0A,0x2222,0x8888},12,40,24,45,25,16,1,0,0},
 {"Slow orbit",92,5,20,{0x8080,0x8210,0x8008,0x9000},{0x8000,0x8080,0x0800,0x8008},18,8,6,96,98,24,3,0,0},
};
static constexpr int NSTY = sizeof(STY) / sizeof(STY[0]);
inline Step mk(int n, int f, int g, int v) { return Step{(uint8_t)clampi(n, 12, 108), (uint8_t)f, (uint8_t)clampi(g, 5, 100), (uint8_t)v, 1, 100, 0, 0}; }
inline void clean(Line& L) { for (int i = 0; i < 64; i++) L.s[i] = mk(48, 0, 60, 100); }
// one line: a short motif, repeated, with a turn at the end; the same style, key, scale and seed always give the same line
inline void makeLine(Line& L, int vi, int sty, int key, int sc, uint32_t seed) {
  const Style& S = STY[clampi(sty, 0, NSTY - 1)]; Rng r; r.s = hash3(seed + 1, (uint32_t)sty * 2 + (uint32_t)vi, 77u) | 1u; for (int i = 0; i < 4; i++) r.next();
  clean(L); L.len = vi ? S.len2 : 16; L.rate = 1; uint16_t m = (vi ? S.m2 : S.m1)[r.next() & 3];
  const int root = (vi ? 48 : 36) + key - (key > 7 ? 12 : 0); int motif[8], d = 0;
  const int t = third(sc), f = fifth(sc), s7 = seventh(sc), sz = SCALE[sc & 7][0];
  const int bass[8] = {0, 0, 0, f, s7 - sz, t, sz, f - sz}, lead[8] = {0, t, f, s7, sz, sz + 1, f + 1, sz + t};
  for (int i = 0; i < 8; i++) {
    if (!vi) motif[i] = i == 0 ? 0 : (r.next() % 10u < (S.walk ? 6u - S.walk : 8u) ? 0 : bass[r.next() & 7]);
    else if (S.walk >= 2) { d = i ? d + (int)(r.next() % 5u) - 2 : lead[r.next() & 3]; d = clampi(d, -1, sz + 3); motif[i] = d; }
    else motif[i] = lead[r.next() % (i & 1 ? 8u : 4u)];
  }
  if (vi == 0 && S.walk == 0) { motif[5] = motif[1]; motif[6] = motif[2]; motif[3] = motif[7] = r.next() & 1 ? t : 0; }
  int cnt = 0;
  for (int i = 0; i < L.len; i++) {
    const bool turn = i >= L.len - 4; bool on = (m >> (15 - (i & 15))) & 1; if (turn && r.next() % 100u < 18) on = !on; if (i >= 16 && r.next() % 100u < 40) on = false;
    if (!on) { r.next(); r.next(); r.next(); continue; }
    int deg = motif[(vi ? cnt : i) & 7]; if (turn && r.next() % 100u < 45) deg = (vi ? lead : bass)[r.next() & 7]; else r.next();
    int n = root + degree(sc, deg); if (!vi && r.next() % 100u < S.oct && i) n += 12;
    int fl = ON; if (r.next() % 100u < S.acc && (i & 3)) fl |= ACC; if (cnt && r.next() % 100u < S.slide && L.s[i - 1].flags & (ON | TIE)) fl |= SLIDE;
    const int gt = (vi ? S.g2 : S.g1) + (int)(r.next() % 20u) - 10, ve = 92 + (int)(r.next() % 20u); L.s[i] = mk(n, fl, gt, ve); cnt++;
    if ((vi ? S.g2 : S.g1) > 90) for (int k = i + 1; k < L.len && k < i + 8 && !((m >> (15 - (k & 15))) & 1); k++) L.s[k].flags = TIE;
  }
  if (!cnt || !vi) { if (!(L.s[0].flags & ON) && (vi || S.walk)) L.s[0] = mk(root, ON, vi ? S.g2 : S.g1, 100); }
}
// ANSWER: line B speaks where line A is silent, with notes that fit what A just said
inline void answer(const Line& A, Line& B, int vi, int key, int sc, uint32_t seed) {
  Rng r; r.s = hash3(seed + 9, 4242, vi) | 1u; for (int i = 0; i < 4; i++) r.next(); clean(B); B.len = A.len; B.rate = A.rate;
  const int root = (vi ? 48 : 36) + key - (key > 7 ? 12 : 0); int last = 0; const int sz = SCALE[sc & 7][0]; int contour = (int)(r.next() % 3u), n = 0;
  for (int i = 0; i < A.len; i++) {
    const Step& a = A.s[i]; if (a.flags & (ON | TIE)) { if (a.flags & ON) for (int d = -21; d < 40; d++) if ((root + degree(sc, d)) % 12 == a.note % 12) { last = ((d % sz) + sz) % sz; break; } continue; }
    const bool edge = i && (A.s[i - 1].flags & (ON | TIE)); if (r.next() % 100u > (edge ? 82u : 42u)) continue;
    static const int8_t C[3][4] = {{2, 4, 2, 0}, {4, 2, 0, 2}, {0, 4, 7, 4}}; int d = last + C[contour][n & 3]; if (d > sz + 4) d -= sz;
    const int gt = 50 + (int)(r.next() % 25u), ve = 88 + (int)(r.next() % 20u); B.s[i] = mk(root + degree(sc, d), ON | ((n & 3) == 3 ? ACC : 0), gt, ve); n++;
  }
}
// VARY: small changes to what is there; step 1 stays. amount 1..8
inline void vary(Line& L, int key, int sc, uint32_t seed, int amount) {
  Rng r; r.s = hash3(seed + 3, 99, L.len) | 1u; for (int i = 0; i < 4; i++) r.next();
  for (int k = 0; k < amount; k++) {
    const int i = 1 + (int)(r.next() % (uint32_t)maxf(1, L.len - 1)), j = (int)(r.next() % L.len); if (i >= L.len) return; Step& s = L.s[i]; const Step o = L.s[j]; const int w = (int)(r.next() % 6u);
    if (s.flags & ON) { if (w == 0 && (o.flags & ON)) s.note = o.note; else if (w == 1) s.flags ^= ACC; else if (w == 2) { if (L.s[i - 1].flags & (ON | TIE)) s.flags ^= SLIDE; } else if (w == 3) s.note = (uint8_t)clampi(s.note + (r.next() & 1 ? 12 : -12), 24, 84); else if (w == 4) s.flags = 0; else s.gate = (uint8_t)(30 + r.next() % 60u); }
    else if (w < 4 && (o.flags & ON)) { s = o; s.flags &= ~SLIDE; }
  }
  (void)key; (void)sc;
}
}
