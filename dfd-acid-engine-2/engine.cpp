// DFD ACID ENGINE 2 · the wrapper: the shared engine behind a C face. GPL-3.0-or-later. No libc, no heap.
#include "../engine/lab.h"
#include "engine.h"
inline void* operator new(unsigned long, void* p) noexcept { return p; }
using namespace mizar;
static_assert(sizeof(step2) == sizeof(Step) && sizeof(pat2) == sizeof(Pat) && (int)NENG == (int)NP && (int)NVP == (int)NV, "engine.h follows mizar.h");
alignas(16) static unsigned char MEM[sizeof(Engine)];
static Engine& E = *(Engine*)MEM;
static Lad inF; static float inHp;
e2_tele E2T;
extern "C" {
void e2_init(float sr) { new (MEM) Engine(); E.init(sr); E.snapAll(); }
void e2_def(int i, const char** id, float* lo, float* hi, float* def, int* steps) { const Def& d = pdef(i); *id = d.id; *lo = d.lo; *hi = d.hi; *def = i == NV + V_RANGE ? 2 : d.def; *steps = d.steps; }
void e2_set(int i, float v) { E.set(i, v); }
void e2_patterns(const pat2* p, const uint8_t* c, int n) { const Pat* s = (const Pat*)p; for (int i = 0; i < SLOTS; i++) E.pat[i] = s[i]; for (int i = 0; i < 64; i++) E.chain[i] = c[i]; E.nchain = n; if (E.ichain >= n) E.ichain = 0; }
void e2_play() { E.play(); } void e2_stop() { E.stop(); }
void e2_slot(int s) { if (E.playing) E.queued = s & 7; else E.slot = s & 7; }
void e2_host(double p16, float bpm, int start) {
  E.set(G_BPM, bpm); const double d = E.pos - p16;
  if (start && !E.playing) { E.play(); E.locate(p16); } else if (start || d > .05 || d < -.05) E.locate(p16); else E.pos = p16;
}
void e2_live(int v, int on, int n, float ve) { if (on) E.liveOn(v & 1, n, ve); else E.liveOff(v & 1, n); }
void e2_panic() { E.panic(); }
static Ev evs[512]; static int nevs;
void e2_process(float* l, float* r, int n) {
  // note-offs that stop() or locate() left before this block
  for (int k = 0; k < E.nev && nevs < 512; k++) { evs[nevs] = E.ev[k]; evs[nevs++].at = 0; }
  E.process(l, r, n);
  for (int k = 0; k < E.nev && nevs < 512; k++) evs[nevs++] = E.ev[k];
  E.nev = 0;
  for (int i = 0; i < 2; i++) { E2T.level[i] = E.lvl[i]; E2T.cut[i] = E.v[i].cut; E2T.now[i] = E.q[i].now; E2T.k[i] = E.q[i].k + E.q[i].wrap; }
  // seconds are made from this on the screen: the 16ths since the running step of line A and of line B began
  E2T.rel = (float)(E.pos - E.base); E2T.playing = E.playing; E2T.slot = E.slot; E2T.chain_at = E.ichain; E2T.bpm = E.p[G_BPM];
}
void e2_filter_in(const float* in, float* out, int n, float amt) {
  const float hz = minf(E.v[0].cut, E.sr * .42f), w = PI * hz / E.sr, g = w * (1.f + w * w * (.33333f + w * w * .1333f)), k = 4.f * E.smooth[V_RES] * .96f;
  for (int i = 0; i < n; i++) { inHp += (in[i] - inHp) * .004f; out[i] = inF.run((in[i] - inHp) * 1.4f, g, k, .8f) * amt * (.12f + .88f * (E.playing || E.v[0].gate ? E.v[0].amp : 1.f)); }
}
int e2_nev() { return nevs; } void e2_clear_ev() { nevs = 0; }
void e2_ev(int k, int* at, uint8_t* st, uint8_t* d1, uint8_t* d2, int* ch) { const Ev& e = evs[k]; *at = e.at; *st = e.st; *d1 = e.d1; *d2 = e.d2; *ch = e.ch; }
int e2_nsnd() { return NSND; } const char* e2_snd_name(int i) { return SND[i].name; } const char* e2_snd_group(int i) { return SND[i].group; }
void e2_sound(float* p, int v, int i) { applySound(p, v & 1, i); }
int e2_nsty() { return NSTY; } const char* e2_sty_name(int i) { return STY[i].name; }
void e2_sty(int i, int* b, int* a, int* c, float* sw, float* pu) { const Style& s = STY[i]; *b = s.bpm; *a = s.snd1; *c = s.snd2; *sw = s.swing; *pu = s.pump; }
const char* e2_scale_name(int i) { return SCALE_NAME[i & 7]; }
int e2_in_scale(int s, int pc) { const uint8_t* q = SCALE[s & 7]; for (int i = 0; i < q[0]; i++) if (q[1 + i] == pc) return 1; return 0; }
void e2_gen(line2* l, int v, int sty, int key, int sc, uint32_t seed) { makeLine(*(Line*)l, v, sty, key, sc, seed); }
void e2_answer(const line2* a, line2* b, int v, int key, int sc, uint32_t seed) { answer(*(const Line*)a, *(Line*)b, v, key, sc, seed); }
void e2_vary(line2* l, int key, int sc, uint32_t seed, int am) { vary(*(Line*)l, key, sc, seed, am); }
}
