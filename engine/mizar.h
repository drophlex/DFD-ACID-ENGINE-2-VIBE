// DFD ACID ENGINE 2 · two-voice bassline composer. One engine for the web, the Vibe, the plug-in and the tests.
// DARK FUNK DURCAL DESIGN · POLARIS SOUND LAB · MERIDA, YUCATAN, MEXICO · GPL-3.0-or-later
//
// Two complete mono synths (saw, pulse, sub, noise > 24 dB filter > amp, one envelope, one LFO with delay) and a two-line
// sequencer whose lines may have different lengths and speeds. 8 pattern slots, a song chain, MIDI out, swing, ratchets,
// probability. No libc, no allocation, no locks. Levels: one voice peaks around -12 dBFS before the output, on purpose.
#pragma once
#include "core.h"
namespace mizar {
enum VP { V_RANGE, V_TUNE, V_SAW, V_PULSE, V_PW, V_PWSRC, V_SUB, V_SUBSHAPE, V_NOISE,
  V_CUT, V_RES, V_ENV, V_FLFO, V_KEYF, V_DRIVE, V_A, V_D, V_S, V_R, V_VCA, V_LRATE, V_LDELAY, V_LSHAPE, V_PLFO,
  V_PORTA, V_ACC, V_ACCDEST, V_CHOR, V_DLY, V_REV, V_PAN, V_LEVEL, V_MUTE, NV };
enum GP { G_BPM = NV * 2, G_SWING, G_TRANSP, G_CROSS, G_DTIME, G_DFB, G_DTONE, G_RSIZE, G_PUMP, G_AGE, G_WARM, G_VOL, NP };
struct Def { const char* id; float lo, hi, def; int steps; };   // steps 0 = continuous
static const Def VD[NV] = {
  {"range",0,3,1,4},{"tune",-12,12,0,0},{"saw",0,1,.8f,0},{"pulse",0,1,0,0},{"pw",0,1,.35f,0},{"pwsrc",0,2,1,3},{"sub",0,1,.3f,0},{"subshape",0,2,0,3},{"noise",0,1,0,0},
  {"cutoff",0,1,.45f,0},{"reso",0,1,.3f,0},{"env",0,1,.45f,0},{"flfo",0,1,0,0},{"keyf",0,1,.4f,0},{"drive",0,1,.15f,0},
  {"attack",0,1,0,0},{"decay",0,1,.42f,0},{"sustain",0,1,.2f,0},{"release",0,1,.2f,0},{"vca",0,1,0,2},{"lrate",0,1,.45f,0},{"ldelay",0,1,0,0},{"lshape",0,3,0,4},{"plfo",0,1,0,0},
  {"porta",0,1,.3f,0},{"accent",0,1,.5f,0},{"accdest",0,1,0,2},{"chorus",0,1,0,0},{"delay",0,1,0,0},{"reverb",0,1,0,0},{"pan",-1,1,0,0},{"level",0,1,.57f,0},{"mute",0,1,0,2}};
static const Def GD[NP - NV * 2] = {
  {"bpm",40,240,124,0},{"swing",0,1,0,0},{"transpose",-24,24,0,49},{"cross",0,1,0,0},{"dtime",0,7,2,8},{"dfb",0,1,.4f,0},{"dtone",0,1,.45f,0},{"rsize",0,1,.45f,0},{"pump",0,1,0,0},{"age",0,1,.2f,0},{"warm",0,1,.2f,0},{"volume",0,1,.8f,0}};
inline const Def& pdef(int i) { return i < NV ? VD[i] : i < NV * 2 ? VD[i - NV] : GD[i - NV * 2]; }
enum { ON = 1, ACC = 2, SLIDE = 4, TIE = 8 };   // SLIDE: glide into this note from the one before. TIE: hold the one before
struct Step { uint8_t note, flags, gate, vel, ratchet, prob, r0, r1; };
struct Line { uint8_t len, rate, r[6]; Step s[64]; };   // rate 0 = half speed, 1 = 16ths, 2 = double
struct Pat { Line l[2]; };
struct Ev { int at; uint8_t st, d1, d2, ch; };
static constexpr int SLOTS = 8, MAXB = 256, DL = 1 << 17, OS = 2;
static const float RATE[3] = {.5f, 1.f, 2.f};
static const float DTIME[8] = {1, 2, 3, 4, 6, 8, 4.f / 3, 8.f / 3};   // in 16ths

struct Lad {   // four one-pole stages in a loop solved without a delay; the input stage saturates softly
  float z[4] = {0, 0, 0, 0};
  inline float run(float x, float g, float k, float dr) {
    const float G = g / (1.f + g), a = 1.f / (1.f + g);
    const float S = ((z[0] * G + z[1]) * G + z[2]) * G * a + z[3] * a;
    const float in = x * (1.f + k * .22f);
    float u = (in - k * S) / (1.f + k * G * G * G * G);
    u = tanhf_(u * dr) / dr;
    for (int i = 0; i < 4; i++) { const float v = (u - z[i]) * G, y = v + z[i]; z[i] = y + v; u = y; }
    return u;
  }
};
struct Half {   // two all-pass paths, 70 dB
  float x1[8] = {0}, y1[8] = {0};
  inline float ap(int i, float x, float k) { const float y = x1[i] + (x - y1[i]) * k; x1[i] = x; y1[i] = y; return y; }
  inline float a(float x) { x = ap(0, x, .0771150798f); x = ap(1, x, .4820706251f); x = ap(2, x, .7968204713f); return ap(3, x, .9412514278f); }
  inline float b(float x) { x = ap(4, x, .2659685265f); x = ap(5, x, .6651041533f); x = ap(6, x, .8841015086f); return ap(7, x, .9820054142f); }
};
struct Voice {
  float ph = 0, sph = 0, pitch = 48, target = 48, env = 0, amp = 0, lph = 0, ldel = 0, acc = 0, accT = 0, vel = 1, drift = 0, driftT = 0, sh = 0, cut = 0, lastOut = 0, osc = 0;
  int stage = 0, sub = 0; bool gate = false, glide = false; Lad f; Rng r;
  Half d; float dc = 0;
  uint8_t held[8]; int nh = 0;
};
struct Seq { int k = -1; double start = 0, off = -1, len = 1; int rat = 0, rn = 1; bool sounding = false; uint8_t note = 0; Step cur; int now = -1, wrap = 0; double next = 0; };

struct Engine {
  float p[NP], sr = 48000, isr = 1.f / 48000, osr = 96000;
  Pat pat[SLOTS]; Voice v[2]; Seq q[2];
  bool playing = false; double pos = 0, base = 0; int slot = 0, queued = -1; uint8_t chain[64]; int nchain = 0, ichain = 0;
  Ev ev[512]; int nev = 0; bool midiOut = true; Rng rng; float peak = 0, gr = 1, lvl[2] = {0, 0}; float scope[512]; int sw = 0;
  float dl[DL], dr[DL]; int dw = 0; float dLen = 9000, dlp[2] = {0, 0}, dhp[2] = {0, 0};
  float cb[2][4096]; int cw = 0; float cph = 0;
  float rb[8][8192]; int rw = 0; float rlp[8]; float lookL[64], lookR[64]; int lw = 0; float smooth[NP]; float duck = 1;
  void init(float s) {
    sr = s; isr = 1.f / s; osr = s * OS;
    for (int i = 0; i < NP; i++) smooth[i] = p[i] = pdef(i).def;
    p[NV + V_RANGE] = 2;
    for (int i = 0; i < SLOTS; i++) clearPat(i);
    for (int i = 0; i < DL; i++) dl[i] = dr[i] = 0;
    for (auto& c : cb) for (float& x : c) x = 0;
    for (auto& c : rb) for (float& x : c) x = 0;
    for (int i = 0; i < 8; i++) rlp[i] = 0;
    for (int i = 0; i < 64; i++) lookL[i] = lookR[i] = 0;
    for (int i = 0; i < 512; i++) scope[i] = 0;
    for (int i = 0; i < 2; i++) { v[i] = Voice(); q[i] = Seq(); lvl[i] = dlp[i] = dhp[i] = 0; } playing = false; pos = base = 0; slot = 0; queued = -1; nchain = ichain = nev = 0; duck = gr = 1; peak = 0;
    v[1].r.s = 0x51F15EEDu; v[1].ph = .37f;
  }
  void snapAll() { for (int i = 0; i < NP; i++) smooth[i] = p[i]; }
  void clearPat(int i) { for (int l = 0; l < 2; l++) { Line& L = pat[i].l[l]; L.len = 16; L.rate = 1; for (Step& s : L.s) s = Step{(uint8_t)(l ? 48 : 36), 0, 60, 100, 1, 100, 0, 0}; } }
  void set(int i, float x) { if (i < 0 || i >= NP) return; const Def& d = pdef(i); p[i] = clampf(x, d.lo, d.hi); }
  // ---- transport
  void play() { base = pos = 0; ichain = 0; if (nchain) slot = chain[0]; queued = -1; resetSeq(); playing = true; }
  void stop() { playing = false; for (int i = 0; i < 2; i++) { seqOff(i, 0); q[i].now = -1; } }
  void resetSeq() { for (int i = 0; i < 2; i++) { seqOff(i, 0); q[i] = Seq(); q[i].next = 0; q[i].k = -1; } }
  void locate(double p16) {   // a host's position: the next step boundary plays (used by the plug-in and the Vibe)
    const double span = barsOf(slot) * 16.0; pos = p16; base = floord(p16 / span) * span;
    for (int i = 0; i < 2; i++) { seqOff(i, 0); const Line& L = pat[slot].l[i]; const double sp = (pos - base) * RATE[L.rate]; int k = (int)sp; if (sp - k > 1e-6) k++; q[i].k = k - 1; q[i].next = stepAt(k) / RATE[L.rate]; }
  }
  double stepAt(int k) const { return k + ((k & 1) ? p[G_SWING] * .5 : 0); }
  int barsOf(int s) const { float m = 1; for (int l = 0; l < 2; l++) { const Line& L = pat[s].l[l]; m = maxf(m, L.len / (16.f * RATE[L.rate])); } int b = (int)m; return b < m ? b + 1 : b; }
  void midi(int at, int st, int d1, int d2, int ch) { if (midiOut && nev < 512) ev[nev++] = Ev{at, (uint8_t)st, (uint8_t)clampi(d1, 0, 127), (uint8_t)d2, (uint8_t)ch}; }
  // ---- notes
  void on(int i, int note, float vel, bool acc, bool glide) {
    Voice& c = v[i]; const bool legato = glide && c.gate;
    c.target = (float)note; c.glide = glide; if (!glide || (!c.gate && c.stage == 0 && c.amp < 1e-4f)) c.pitch = c.target;
    c.vel = .45f + .55f * vel; c.accT = acc ? 1.f : 0.f; if (!legato) { c.stage = 1; c.ldel = 0; if (p[i * NV + V_LSHAPE] == 3) c.sh = c.r.bi(); }
    c.gate = true;
  }
  void off(int i) { v[i].gate = false; if (v[i].stage) v[i].stage = 3; }
  void seqOff(int i, int at) { Seq& s = q[i]; if (s.sounding) { off(i); midi(at, 0x80, s.note, 0, i); s.sounding = false; } }
  void liveOn(int i, int note, float vel) { Voice& c = v[i]; const bool leg = c.nh > 0; if (c.nh == 8) { for (int k = 1; k < 8; k++) c.held[k - 1] = c.held[k]; c.nh = 7; } c.held[c.nh++] = (uint8_t)note; on(i, note, vel, vel > .92f, leg); }
  void liveOff(int i, int note) { Voice& c = v[i]; int w = 0; const bool top = c.nh && c.held[c.nh - 1] == note; for (int k = 0; k < c.nh; k++) if (c.held[k] != note) c.held[w++] = c.held[k]; c.nh = w; if (!w) off(i); else if (top) on(i, c.held[w - 1], .8f, false, true); }
  void panic() { for (int i = 0; i < 2; i++) { v[i].nh = 0; off(i); q[i].sounding = false; } }
  void fire(int i, int at, bool first) {
    Seq& s = q[i]; const Step& c = s.cur; const int n = clampi(c.note + (int)p[G_TRANSP], 0, 127); const bool gl = first && (c.flags & SLIDE);
    if (s.sounding && !gl) seqOff(i, at);
    const uint8_t old = s.note; const bool was = s.sounding;
    on(i, n, c.vel / 127.f, c.flags & ACC, gl); midi(at, 0x90, n, clampi(c.vel + ((c.flags & ACC) ? 22 : 0), 1, 127), i);
    if (was && gl) midi(at, 0x80, old, 0, i);
    s.note = (uint8_t)n; s.sounding = true;
  }
  void tick(int at) {
    double rel = pos - base;
    const double span = barsOf(slot) * 16.0;
    if (rel >= span - 1e-9) {
      base += span; rel = pos - base; int nx = slot;
      if (queued >= 0) { nx = queued; queued = -1; } else if (nchain) { ichain = (ichain + 1) % nchain; nx = chain[ichain]; }
      if (nx != slot || nchain) for (int i = 0; i < 2; i++) { q[i].k = -1; q[i].next = 0; }
      else for (int i = 0; i < 2; i++) { q[i].next -= span; q[i].off -= span; q[i].start -= span; q[i].k -= (int)(span * RATE[pat[slot].l[i].rate]); q[i].wrap += (int)(span * RATE[pat[slot].l[i].rate]); }
      if (nx != slot || nchain) for (int i = 0; i < 2; i++) q[i].wrap = 0;
      slot = nx;
    }
    for (int i = 0; i < 2; i++) {
      Seq& s = q[i]; const Line& L = pat[slot].l[i]; const double r = RATE[L.rate];
      if (rel + 1e-9 >= s.next) {
        s.k++; const int idx = ((s.k + s.wrap) % L.len + L.len) % L.len; s.now = idx; const Step& c = L.s[idx];
        s.start = s.next; s.next = stepAt(s.k + 1) / r; s.len = s.next - s.start; s.rat = 0; s.rn = 0;
        const bool tie = (c.flags & TIE) && s.sounding;
        const bool hit = !tie && (c.flags & ON) && (c.prob >= 100 || rng.uni() * 100.f < c.prob);
        if (hit) { s.cur = c; s.rn = clampi(c.ratchet, 1, 8); fire(i, at, true); s.rat = 1; }
        else if (!tie) seqOff(i, at);
        if (hit || tie) {
          const Step& nx = L.s[(idx + 1) % L.len];
          const bool hold = (nx.flags & TIE) || ((nx.flags & ON) && (nx.flags & SLIDE));
          const float g = hit ? c.gate : s.cur.gate; const double part = s.len / (s.rn > 1 ? s.rn : 1);
          s.off = hold && s.rn <= 1 ? s.next + 1e-3 : s.start + part * minf(g, 97) * .01;
        }
      } else if (s.rn > 1) {
        const double part = s.len / s.rn;
        if (s.rat < s.rn && rel >= s.start + part * s.rat) { fire(i, at, false); s.off = s.start + part * (s.rat + minf(s.cur.gate, 90) * .01); s.rat++; }
      }
      if (s.sounding && rel >= s.off) seqOff(i, at);
    }
    pos += p[G_BPM] * 4.0 / 60.0 * isr;
  }
  // ---- one voice, one output sample (2x inside)
  float voice(int i, float crossIn) {
    Voice& c = v[i]; const float* P = smooth + i * NV; const float* R = p + i * NV;
    // control: envelope, LFO, pitch
    const float A = tA[i], D = tD[i], RL = tR[i];
    if (c.stage == 1) { c.env += (1.25f - c.env) * A; if (c.env >= 1) { c.env = 1; c.stage = 2; } }
    else if (c.stage == 2) c.env += (P[V_S] - c.env) * D;
    else { c.env += (-.0005f - c.env) * RL; if (c.env <= 0) { c.env = 0; c.stage = 0; } }
    c.lph += lInc[i]; if (c.lph >= 1) { c.lph -= 1; c.sh = c.r.bi(); }
    float l; const int sh = (int)R[V_LSHAPE];
    if (sh == 0) l = c.lph < .5f ? 4 * c.lph - 1 : 3 - 4 * c.lph; else if (sh == 1) l = 1 - 2 * c.lph; else if (sh == 2) l = c.lph < .5f ? 1.f : -1.f; else l = c.sh;
    if (c.ldel < 1) { c.ldel += lDel[i]; if (c.ldel > 1) c.ldel = 1; } const float lf = l * c.ldel * c.ldel;
    c.pitch += (c.target - c.pitch) * (c.glide ? gl[i] : 1.f); c.acc += (c.accT - c.acc) * aS;
    c.drift += (c.driftT - c.drift) * 2e-5f; if ((c.r.next() & 16383) == 0) c.driftT = c.r.bi();
    const float age = p[G_AGE], ac = c.acc * P[V_ACC];
    const float note = c.pitch + 12.f * (R[V_RANGE] - 1) + P[V_TUNE] + c.drift * age * .22f + (i ? .03f : -.03f) * age + lf * P[V_PLFO] * P[V_PLFO] * 12.f;
    const float dt = minf(mtof(note) * isr / OS, .45f);
    const float pm = R[V_PWSRC] == 0 ? .5f + .5f * lf : R[V_PWSRC] == 1 ? 1.f : c.env; const float pw = .5f + .45f * P[V_PW] * pm;
    const float accF = R[V_ACCDEST] == 0 ? ac : 0;
    // 0..1 > 16 Hz .. 17 kHz, the envelope opens up to 7 octaves
    float oc = P[V_CUT] * 10.f + P[V_ENV] * c.env * (7.f + accF * 1.5f) + accF * 1.0f + lf * P[V_FLFO] * 3.f + P[V_KEYF] * (note - 48.f) / 12.f + (c.vel - 1.f) * 1.2f + crossIn * smooth[G_CROSS] * 3.f + c.drift * age * .06f;
    float hz = clampf(16.35f * exp2f_(oc), 16.f, 18000.f); c.cut = hz; hz = minf(hz, sr * .46f);
    const float w = PI * hz / osr, g = w * (1.f + w * w * (.33333f + w * w * .1333f));   // tan
    const float res = clampf(P[V_RES] + accF * .1f, 0, 1), k = 4.15f * res;
    const float dr = .55f + 3.2f * P[V_DRIVE] * P[V_DRIVE], mk = 1.f / (1.f + 1.1f * P[V_DRIVE] * P[V_DRIVE]);
    const float vcaT = R[V_VCA] == 1 ? (c.gate ? 1.f : 0.f) : c.env;
    float o = 0;
    for (int s = 0; s < OS; s++) {
      c.ph += dt; if (c.ph >= 1) { c.ph -= 1; c.sub = (c.sub + 1) & 3; }
      const float t = c.ph; float x = 0;
      float sw_ = 2 * t - 1 - polyblep(t, dt); float t2 = t + 1 - pw; if (t2 >= 1) t2 -= 1;
      float pu = (t < pw ? 1.f : -1.f) + polyblep(t, dt) - polyblep(t2, dt) - (2 * pw - 1);
      x += sw_ * P[V_SAW] + pu * P[V_PULSE] * .85f;
      const int ss = (int)R[V_SUBSHAPE]; const float d2 = ss ? dt * .25f : dt * .5f; const float sp = ss ? (c.sub + t) * .25f : ((c.sub & 1) + t) * .5f; const float swd = ss == 2 ? .25f : .5f;
      float q2 = sp + 1 - swd; if (q2 >= 1) q2 -= 1; x += ((sp < swd ? 1.f : -1.f) + polyblep(sp, d2) - polyblep(q2, d2) - (2 * swd - 1)) * P[V_SUB] * .8f;
      c.osc = sw_; if (P[V_NOISE] > .001f) x += c.r.bi() * P[V_NOISE] * .7f;
      float y = c.f.run(x * .55f, g, k, dr) * mk;
      if (s == 0) o = c.d.a(y); else o = (o + c.d.b(y)) * .5f;   // half-band decimator
    }
    c.amp += (vcaT - c.amp) * aA; o *= c.amp * c.vel * (.62f + .5f * ac);
    c.dc += (o - c.dc) * dcK; return o - c.dc;
  }
  float tA[2], tD[2], tR[2], lInc[2], lDel[2], gl[2], aS, aA, dcK;
  static float lp(float& z, float x, float a) { z += (x - z) * a; return z; }
  void process(float* L, float* Rr, int n) {
    nev = 0; aS = onepole(60, sr); aA = onepole(420, sr); dcK = onepole(8, sr);
    for (int i = 0; i < 2; i++) {
      const float* R = p + i * NV; auto coef = [&](float t) { return 1.f - expf_(-1.f / (t * sr)); };
      tA[i] = coef(.0009f * exp2f_(R[V_A] * 11.f) * .62f); tD[i] = coef(.0065f * exp2f_(R[V_D] * 10.f)); tR[i] = coef(.004f * exp2f_(R[V_R] * 9.5f));
      lInc[i] = .06f * exp2f_(R[V_LRATE] * 8.8f) * isr; lDel[i] = R[V_LDELAY] < .01f ? 1.f : isr / (3.f * R[V_LDELAY]); gl[i] = coef(.004f + .35f * R[V_PORTA] * R[V_PORTA]);
    }
    const float sm = onepole(35, sr), dTar = minf(DTIME[(int)p[G_DTIME]] * 15.f / p[G_BPM] * sr, DL - 8.f);
    const float dcut = onepole(400.f * exp2f_(p[G_DTONE] * 5.f), sr), dh = onepole(120, sr), rdec = .55f + .4f * p[G_RSIZE], rd = onepole(5200, sr);
    const float vol = p[G_VOL] * p[G_VOL] * 3.1f, lrel = 1.f - expf_(-1.f / (.12f * sr)), latk = 1.f - expf_(-1.f / (.0004f * sr));
    static const int RT[8] = {1423, 1777, 2137, 2503, 2963, 3307, 3691, 4127}; const float rs = minf(sr / 48000.f, 1.9f);
    for (int s = 0; s < n; s++) {
      for (int i = 0; i < NP; i++) smooth[i] += (p[i] - smooth[i]) * sm;
      if (playing) tick(s);
      const float o1 = voice(1, 0), o0 = voice(0, v[1].osc * v[1].amp); const float o[2] = {o0, o1};
      const double beat = pos * .25; const float bf = (float)(beat - floord(beat)); const float du = playing ? 1.f - smooth[G_PUMP] * expf_(-bf * 7.f) * .92f : 1.f; duck += (du - duck) * aA;
      float l = 0, r = 0, ds = 0, rsn = 0; cph += .55f * isr; if (cph >= 1) cph -= 1; const float tri = cph < .5f ? 4 * cph - 1 : 3 - 4 * cph;
      for (int i = 0; i < 2; i++) {
        const float* P = smooth + i * NV; const float mt = 2.5f * P[V_LEVEL] * P[V_LEVEL] * (1 - P[V_MUTE]); const float x = o[i] * mt * duck; lvl[i] = maxf(fabsf_(x), lvl[i] * .9998f);
        cb[i][cw] = x; const float dep = P[V_CHOR]; float cl = x, cr = x;
        if (dep > .001f) { auto rdc = [&](float ms) { const float d = ms * .001f * sr; const int di = (int)d; const float f = d - di; return cb[i][(cw - di) & 4095] * (1 - f) + cb[i][(cw - di - 1) & 4095] * f; };
          const float a = rdc(4.2f + 1.9f * tri), b = rdc(4.2f - 1.9f * tri); cl = x * (1 - .3f * dep) + (a) * .75f * dep; cr = x * (1 - .3f * dep) + (b) * .75f * dep; }
        const float pl = P[V_PAN] < 0 ? 1.f : 1.f - P[V_PAN], pr = P[V_PAN] > 0 ? 1.f : 1.f + P[V_PAN];
        l += cl * pl; r += cr * pr; ds += x * P[V_DLY]; rsn += x * P[V_REV];
      }
      cw = (cw + 1) & 4095;
      dLen += (dTar - dLen) * .0004f; const int di = (int)dLen; const float df = dLen - di; auto rdd = [&](float* b) { return b[(dw - di) & (DL - 1)] * (1 - df) + b[(dw - di - 1) & (DL - 1)] * df; };
      float el = rdd(dl), er = rdd(dr); lp(dlp[0], el, dcut); lp(dlp[1], er, dcut); el = dlp[0] - lp(dhp[0], dlp[0], dh); er = dlp[1] - lp(dhp[1], dlp[1], dh);
      const float fb = smooth[G_DFB] * .88f; dl[dw] = tanhf_(ds * .9f + er * fb); dr[dw] = tanhf_(el * (.25f + .75f * fb)); dw = (dw + 1) & (DL - 1); l += el; r += er;
      // eight-line reverb, only fed by the sends
      float x[8], sum = 0; for (int i = 0; i < 8; i++) { x[i] = lp(rlp[i], rb[i][(rw - (int)(RT[i] * rs)) & 8191], rd); sum += x[i]; } sum *= .25f;
      const float ri = rsn + (el + er) * .12f; for (int i = 0; i < 8; i++) rb[i][rw] = (x[i] - sum) * rdec + ((i & 1) ? -ri : ri) * .45f; rw = (rw + 1) & 8191;
      l += (x[0] - x[2] + x[4] - x[6]) * .42f; r += (x[1] - x[3] + x[5] - x[7]) * .42f;
      // warmth: a gentle, level-matched curve; then the look-ahead limiter (it should hardly ever work)
      const float wm = smooth[G_WARM]; if (wm > .001f) { const float d = 1 + wm * 1.6f; l += (tanhf_(l * d) / d * (1 + wm * .12f) - l) * wm; r += (tanhf_(r * d) / d * (1 + wm * .12f) - r) * wm; }
      l *= vol; r *= vol; const float pk = maxf(fabsf_(l), fabsf_(r)), want = pk > .89f ? .89f / pk : 1.f; gr += (want - gr) * (want < gr ? latk : lrel);
      const float ol = lookL[lw], or_ = lookR[lw]; lookL[lw] = l; lookR[lw] = r; lw = (lw + 1) & 63;
      L[s] = clampf(ol * gr, -.95f, .95f); Rr[s] = clampf(or_ * gr, -.95f, .95f); peak = maxf(peak * .9997f, fabsf_(L[s])); scope[sw] = (L[s] + Rr[s]) * .5f; sw = (sw + 1) & 511;
    }
  }
};
}
