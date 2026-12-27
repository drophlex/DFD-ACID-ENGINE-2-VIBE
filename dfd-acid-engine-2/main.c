/* SPDX-License-Identifier: GPL-3.0-or-later
 * DFD ACID ENGINE 2 – a native Vibe for VIBE FM. DARK FUNK DURCAL DESIGN · DESARROLLADO EN POLARIS SOUND LAB · MÉRIDA, YUCATÁN,
 * MÉXICO. Instagram @polaris.sound.lab · YouTube PolarisSoundLab · donate: PayPal drophlex@gmail.com
 *
 * Two complete mono synths and two lines that answer each other: the engine of the web version and the plug-in
 * (engine/mizar.h, unchanged), its 24 sounds and its line generator (engine/lab.h). What the FM-1 could not: the planet
 * on the 480 x 320 screen and on the stage, IN 1 as a sidechain or through voice A's filter, sample-exact MIDI out,
 * CV / gate, the DAW's song position, the Editor.
 *
 * Everything works from the knobs, the way the hub's UI guide asks: A the voice, B its sound, DATA the line, K6 the
 * sequencer – where A is the step and B its note (Sven Trogus' idea for DFD ACID ENGINE, kept here), SHIFT + A / B are
 * cutoff and resonance on every page.
 *
 * Two flows (VIBE_PARALLEL_AUDIO). The audio flow owns the engine; the control flow owns the pages and the edit copy of the
 * patterns. What crosses: parameters (single floats), the patterns (a swap with a request / acknowledge counter), commands
 * (a ring: one writer, one reader), notes that sounded (a ring the other way), telemetry (single words the audio writes).
 */
#include "vibe.h"
#include "vibe_dsp.h"
#include "vibe_gfx.h"
#include "engine.h"
#include "planet.h"
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
VIBE_PARALLEL_AUDIO

#define VERSION "1.0.0"
#define ORA 0xFF3D00
#define ORD 0xCC3100
#define ICE 0x8CC8E2
#define SLA 0x3D5866
#define INK 0x141516
#define PAP 0xEEEEEE
#define WEL 0xDEDEDE
#define BEA 0xCECECE
#define LIN 0xBEBEBE
#define DIM 0x5D6267
#define NIG 0x0B0C0D
#define WHI 0xFFFFFF
static const uint32_t VCOL[2] = { ORA, SLA }, VDARK[2] = { ORA, ICE };

/* ---------------------------------------------------------------------------------------------- parameters */
enum { X_STYLE = NENG, X_KEY, X_SCALE, X_IN, X_INAMT, X_MIDIOUT, X_MIDICH, X_SPLIT, NPAR };
static vibe_param PL[NPAR];
static const char *GR[NPAR];
static float pv[NPAR];
static const char *const N_VP[NVP] = { "Octave", "Tune", "Saw", "Pulse", "Width", "Width by", "Sub", "Sub shape", "Noise", "Cutoff", "Resonance", "Envelope", "LFO filter", "Follow keys", "Drive",
  "Attack", "Decay", "Sustain", "Release", "Amp", "LFO speed", "LFO delay", "LFO shape", "LFO pitch", "Glide", "Accent", "Accent to", "Chorus", "Echo", "Reverb", "Pan", "Level", "Mute" };
static const char *const N_G[NENG - Q_BPM] = { "Tempo", "Swing", "Transpose", "B bends A", "Echo time", "Echo repeat", "Echo tone", "Reverb size", "Pump", "Age", "Warmth", "Volume" };
static const char *const C_OCT[] = { "16'", "8'", "4'", "2'" }, *const C_PWS[] = { "LFO", "HAND", "ENV" }, *const C_SUB[] = { "1 OCT", "2 OCT", "2 OCT P" }, *const C_LFO[] = { "TRI", "SAW", "SQUARE", "RANDOM" },
  *const C_AMP[] = { "ENV", "GATE" }, *const C_ACC[] = { "FILTER+AMP", "AMP" }, *const C_ONOFF[] = { "OFF", "ON" }, *const C_ECHO[] = { "1/16", "1/8", "3/16", "1/4", "3/8", "1/2", "1/8 T", "1/4 T" },
  *const C_IN[] = { "OFF", "DUCK", "FILTER", "BOTH" }, *const C_SPL[] = { "ONE CHANNEL", "B ONE UP" }, *const NN[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
static const char *const C_CH[] = { "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16" };
static const char *STYN[24], *SCLN[8];
static char IDS[NPAR][16], NMS[NPAR][24];
static void cat(char *d, const char *s) { strcpy(d + strlen(d), s); }
static void params_build(void)
{
  for (int i = 0; i < NENG; i++) {
    vibe_param *p = &PL[i]; const char *id; int st, v = i / NVP, k = i % NVP; e2_def(i, &id, &p->min, &p->max, &p->def, &st);
    if (i < Q_BPM) { strcpy(IDS[i], v ? "b_" : "a_"); cat(IDS[i], id); strcpy(NMS[i], N_VP[k]); } else { strcpy(IDS[i], id); strcpy(NMS[i], N_G[i - Q_BPM]); }
    p->id = IDS[i]; p->name = NMS[i]; p->unit = ""; p->steps = st > 1 ? st : 0; p->choices = 0;
    if (i < Q_BPM) {
      static const char *const T[2][6] = { { "A \xC2\xB7 OSCILLATORS", "A \xC2\xB7 FILTER", "A \xC2\xB7 ENVELOPE", "A \xC2\xB7 LFO", "A \xC2\xB7 ACCENT & GLIDE", "A \xC2\xB7 MIX" }, { "B \xC2\xB7 OSCILLATORS", "B \xC2\xB7 FILTER", "B \xC2\xB7 ENVELOPE", "B \xC2\xB7 LFO", "B \xC2\xB7 ACCENT & GLIDE", "B \xC2\xB7 MIX" } };
      GR[i] = T[v][k <= P_NOISE ? 0 : k <= P_DRIVE ? 1 : k <= P_VCA ? 2 : k <= P_PLFO ? 3 : k <= P_ACCDEST ? 4 : 5];
      p->choices = k == P_RANGE ? C_OCT : k == P_PWSRC ? C_PWS : k == P_SUBSHAPE ? C_SUB : k == P_LSHAPE ? C_LFO : k == P_VCA ? C_AMP : k == P_ACCDEST ? C_ACC : k == P_MUTE ? C_ONOFF : 0;
      if (k == P_TUNE) p->unit = "st";
    } else { GR[i] = i <= Q_TRANSP ? "SONG \xC2\xB7 GROOVE" : i == Q_CROSS || i == Q_PUMP ? "SONG \xC2\xB7 MOVEMENT" : i <= Q_RSIZE ? "SONG \xC2\xB7 SPACE" : "SONG \xC2\xB7 OUTPUT"; if (i == Q_DTIME) p->choices = C_ECHO; if (i == Q_BPM) p->unit = "BPM"; if (i == Q_TRANSP) p->unit = "st"; }
  }
  for (int i = 0; i < e2_nsty(); i++) STYN[i] = e2_sty_name(i);
  for (int i = 0; i < 8; i++) SCLN[i] = e2_scale_name(i);
  const vibe_param X[NPAR - NENG] = {
    { "style", "Style", 0, (float)(e2_nsty() - 1), 2, "", e2_nsty(), STYN }, { "key", "Key", 0, 11, 9, "", 12, NN }, { "scale", "Scale", 0, 7, 0, "", 8, SCLN },
    { "in_mode", "Input 1", 0, 3, 0, "", 4, C_IN }, { "in_amount", "Input amount", 0, 1, 0.6f, "", 0, 0 }, { "midi_out", "MIDI out", 0, 1, 1, "", 2, C_ONOFF }, { "midi_ch", "MIDI channel", 1, 16, 1, "", 16, C_CH }, { "midi_split", "Voice B goes to", 0, 1, 0, "", 2, C_SPL } };
  for (int i = NENG; i < NPAR; i++) { PL[i] = X[i - NENG]; GR[i] = i <= X_SCALE ? "SONG \xC2\xB7 IDEAS" : i <= X_INAMT ? "SONG \xC2\xB7 INPUT" : "SONG \xC2\xB7 MIDI"; }
  PL[Q_VOL].def = 0.88f;
  for (int i = 0; i < NPAR; i++) pv[i] = PL[i].def;
}

/* ---------------------------------------------------------------------------------------------- between the flows */
static pat2 ED[8], XP[8]; static uint8_t chain[64], xchain[64]; static int nchain, xn;
static volatile int pat_req, pat_ack;
enum { C_PLAY, C_STOP, C_SLOT, C_ON, C_OFF, C_PANIC };
typedef struct { uint8_t c, a, b; float f; } cmd_t; static cmd_t CQ[128]; static volatile int cw, cr;
typedef struct { uint8_t v, n, acc; int k; } snd_t; static snd_t SQ[64]; static volatile int sw, srd;
static volatile int a_host; static volatile float a_in; static float SR;
static void cmd(int c, int a, int b, float f) { int w = cw, n = (w + 1) & 127; if (n == cr) return; CQ[w].c = (uint8_t)c; CQ[w].a = (uint8_t)a; CQ[w].b = (uint8_t)b; CQ[w].f = f; VIBE_RELEASE(); cw = n; }

/* ---------------------------------------------------------------------------------------------- the control flow's state */
enum { PG_PLAY, PG_FILT, PG_OSC, PG_MOD, PG_FX, PG_SEQ };
static const char *const PGN[6] = { "PLAY", "FILTER", "OSC", "MOTION", "SPACE", "SEQ" };
static int page, sub, vo, sel[2], slot, shift, help, about, rec, snd[2], seed = 1, keep[2], push_due, save_due, want_play, dub[2], clip_ok, held_n;
static float dub_was[2]; static line2 clip; static uint64_t save_at;
static uint32_t rs = 0x2545F491u;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static void mark(void) { save_due = 1; save_at = vibe_frames() + (uint64_t)(SR * 2); }
static void push(void) { push_due = 1; if (pat_req != pat_ack) return; for (int i = 0; i < 8; i++) XP[i] = ED[i]; for (int i = 0; i < 64; i++) xchain[i] = chain[i]; xn = nchain; VIBE_RELEASE(); pat_req++; push_due = 0; }
static void changed(void) { push(); mark(); }
static line2 *ln(int v) { return &ED[slot].l[v]; }
static step2 *cur(void) { return &ln(vo)->s[sel[vo]]; }
#define NUNDO 12
typedef struct { pat2 p; int slot; } undo_t; static undo_t UN[NUNDO]; static int un_n, un_w;
static void undo_mark(void) { UN[un_w].p = ED[slot]; UN[un_w].slot = slot; un_w = (un_w + 1) % NUNDO; if (un_n < NUNDO) un_n++; }
static void undo(void) { if (!un_n) return; un_w = (un_w + NUNDO - 1) % NUNDO; un_n--; slot = UN[un_w].slot; ED[slot] = UN[un_w].p; cmd(C_SLOT, slot, 0, 0); changed(); }
static void setp(int i, float v)
{
  const vibe_param *p = &PL[i]; v = vd_clamp(v, p->min, p->max); if (p->steps > 1) v = (float)(int)(v + (v >= 0 ? 0.5f : -0.5f));
  pv[i] = v; vibe_param_set(i, v); if (i < NENG) e2_set(i, v); if (i == Q_BPM) vibe_tempo_set(v); if (i == X_IN && v > 0) vibe_request(VIBE_REQ_AUDIO_INPUT); mark();
}
static void setv(int k, float v) { setp(vo * NVP + k, v); }
static float getv(int k) { return pv[vo * NVP + k]; }
static void set_sound(int v, int n) { float t[NENG]; for (int i = 0; i < NENG; i++) t[i] = pv[i]; e2_sound(t, v, n); for (int i = v * NVP; i < (v + 1) * NVP; i++) if (t[i] != pv[i]) setp(i, t[i]); snd[v] = n; }
static void gen(int mask) { for (int v = 0; v < 2; v++) if (mask >> v & 1 && !keep[v]) e2_gen(ln(v), v, (int)pv[X_STYLE], (int)pv[X_KEY], (int)pv[X_SCALE], (uint32_t)seed); for (int v = 0; v < 2; v++) if (sel[v] >= ln(v)->len) sel[v] = 0; changed(); }
static void new_idea(int mask) { undo_mark(); rs ^= (uint32_t)vibe_frames() * 2654435761u; seed = 1 + (int)(rnd() % 998); gen(mask); }
static void step_idea(int d) { undo_mark(); seed = ((seed - 1 + d) % 999 + 999) % 999 + 1; gen(3); }
static void set_style(int s) { int bpm, a, b; float sg, pu; e2_sty(s, &bpm, &a, &b, &sg, &pu); undo_mark(); setp(X_STYLE, (float)s); if (!keep[0]) set_sound(0, a); if (!keep[1]) set_sound(1, b); if (!a_host) setp(Q_BPM, (float)bpm); setp(Q_SWING, sg); setp(Q_PUMP, pu); gen(3); }
static void set_key(int k) { int o = (int)pv[X_KEY]; k = (k % 12 + 12) % 12; if (k == o) return; int d = (k > 7 ? k - 12 : k) - (o > 7 ? o - 12 : o); setp(X_KEY, (float)k); for (int p = 0; p < 8; p++) for (int v = 0; v < 2; v++) for (int i = 0; i < 64; i++) { int n = ED[p].l[v].s[i].note + d; ED[p].l[v].s[i].note = (uint8_t)(n < 12 ? n + 12 : n > 108 ? n - 12 : n); } changed(); }
static void set_scale(int s) { s = s < 0 ? 0 : s > 7 ? 7 : s; setp(X_SCALE, (float)s); int key = (int)pv[X_KEY]; for (int p = 0; p < 8; p++) for (int v = 0; v < 2; v++) for (int i = 0; i < 64; i++) { step2 *q = &ED[p].l[v].s[i]; for (int t = 0; t < 4 && !e2_in_scale(s, ((q->note - key) % 12 + 12) % 12); t++) q->note--; } changed(); }
static void answer(void) { int o = 1 - vo; if (keep[o]) return; undo_mark(); rs ^= (uint32_t)vibe_frames(); e2_answer(ln(vo), ln(o), o, (int)pv[X_KEY], (int)pv[X_SCALE], rnd()); if (sel[o] >= ln(o)->len) sel[o] = 0; changed(); }
static void vary(void) { undo_mark(); rs ^= (uint32_t)vibe_frames(); for (int v = 0; v < 2; v++) if (!keep[v]) e2_vary(ln(v), (int)pv[X_KEY], (int)pv[X_SCALE], rnd(), 4); changed(); }
static void go_slot(int s) { slot = s & 7; for (int v = 0; v < 2; v++) if (sel[v] >= ln(v)->len) sel[v] = 0; cmd(C_SLOT, slot, 0, 0); mark(); }
static void play(int on) { if (a_host) return; want_play = on; cmd(on ? C_PLAY : C_STOP, 0, 0, 0); }
static void hear(int n) { if (!E2T.playing) { cmd(C_ON, vo, n, 0.8f); cmd(C_OFF, vo, n, 0); } }
static void solo(int v) { int o = 1 - v; setp(v * NVP + P_MUTE, 0); setp(o * NVP + P_MUTE, pv[o * NVP + P_MUTE] > 0.5f ? 0 : 1); }

/* ---------------------------------------------------------------------------------------------- storage */
typedef struct { uint32_t magic; int16_t slot, page, vo, seed, snd[2], keep[2], nchain, pad; uint8_t chain[64]; pat2 p[8]; } save_t;
#define MAGIC 0xDFD20001u
static save_t SV;
static void save_now(void) { SV.magic = MAGIC; SV.slot = (int16_t)slot; SV.page = (int16_t)page; SV.vo = (int16_t)vo; SV.seed = (int16_t)seed; SV.nchain = (int16_t)nchain; for (int v = 0; v < 2; v++) { SV.snd[v] = (int16_t)snd[v]; SV.keep[v] = (int16_t)keep[v]; } for (int i = 0; i < 64; i++) SV.chain[i] = chain[i]; for (int i = 0; i < 8; i++) SV.p[i] = ED[i]; vibe_store_write("state.bin", &SV, (int)sizeof SV); vibe_store_write("params.bin", pv, (int)sizeof pv); save_due = 0; }
static int load(void)
{
  if (vibe_store_read("state.bin", &SV, (int)sizeof SV) != (int)sizeof SV || SV.magic != MAGIC) return 0; float t[NPAR]; if (vibe_store_read("params.bin", t, (int)sizeof t) != (int)sizeof t) return 0;
  for (int i = 0; i < 8; i++) { ED[i] = SV.p[i]; for (int v = 0; v < 2; v++) { line2 *l = &ED[i].l[v]; if (l->len < 1 || l->len > 64) l->len = 16; if (l->rate > 2) l->rate = 1; } }
  slot = SV.slot & 7; page = SV.page >= 0 && SV.page < 6 ? SV.page : 0; vo = SV.vo & 1; seed = SV.seed; nchain = SV.nchain < 0 || SV.nchain > 64 ? 0 : SV.nchain; for (int v = 0; v < 2; v++) { snd[v] = SV.snd[v] >= 0 && SV.snd[v] < e2_nsnd() ? SV.snd[v] : 0; keep[v] = SV.keep[v]; }
  for (int i = 0; i < 64; i++) chain[i] = SV.chain[i] & 7;
  for (int i = 0; i < NPAR; i++) if (t[i] == t[i]) setp(i, t[i]);
  return 1;
}

/* ---------------------------------------------------------------------------------------------- pages: values and soft keys */
enum { Z_NOTE = 200, Z_GATE, Z_VEL, Z_REP, Z_CHANCE, Z_LEN, Z_RATE, Z_PAT, Z_NONE };
#define V(k) (100 + (k))   /* a value of the voice in hand */
static const int KN[8][8] = {
  { X_STYLE, X_KEY, X_SCALE, Q_BPM, Q_SWING, Q_TRANSP, Q_PUMP, Q_CROSS },
  { V(P_CUT), V(P_RES), V(P_ENV), V(P_D), V(P_DRIVE), V(P_KEYF), V(P_ACC), V(P_PORTA) },
  { V(P_SAW), V(P_PULSE), V(P_SUB), V(P_NOISE), V(P_PW), V(P_TUNE), V(P_LEVEL), V(P_PAN) },
  { V(P_A), V(P_D), V(P_S), V(P_R), V(P_LRATE), V(P_FLFO), V(P_PLFO), V(P_LDELAY) },
  { V(P_CHOR), V(P_DLY), V(P_REV), V(P_PAN), Q_DTIME, Q_DFB, Q_DTONE, Q_RSIZE },
  { Z_NOTE, Z_GATE, Z_VEL, Z_REP, Z_CHANCE, Z_LEN, Z_RATE, Q_SWING },
  { Q_AGE, Q_WARM, Q_CROSS, Q_VOL, X_INAMT, X_MIDICH, Q_PUMP, Q_SWING },     /* SPACE, second leaf: OUTPUT */
  { Z_PAT, Q_BPM, Q_TRANSP, Q_VOL, Z_LEN, Z_RATE, Q_SWING, Q_PUMP },         /* SEQ, second leaf: SONG */
};
static int leaf(void) { return sub ? (page == PG_FX ? 6 : page == PG_SEQ ? 7 : page) : page; }
static const char *const SOFT[8][2][6] = {
  { { "NEW", "VARY", "ANSWER", "UNDO", "MUTE A", "MUTE B" }, { "NEW A", "NEW B", "COPY", "PASTE", "KEEP A", "KEEP B" } },
  { { "VOICE", "SOUND-", "SOUND+", "OCTAVE", "ACC TO", "MUTE" }, { "VOICE", "SOUND-", "SOUND+", "OCTAVE", "ACC TO", "SOLO" } },
  { { "VOICE", "OCTAVE", "WIDTH", "SUB", "RESET", "MUTE" }, { "VOICE", "OCTAVE", "WIDTH", "SUB", "RESET", "SOLO" } },
  { { "VOICE", "LFO", "AMP", "SOUND+", "RESET", "MUTE" }, { "VOICE", "LFO", "AMP", "SOUND-", "RESET", "SOLO" } },
  { { "VOICE", "DUB A", "DUB B", "TIME", "MUTE", "OUTPUT" }, { "VOICE", "DUB A", "DUB B", "TIME", "SOLO", "OUTPUT" } },
  { { "ACCENT", "SLIDE", "HOLD", "VOICE", "PAGE", "SONG" }, { "COPY", "PASTE", "CLEAR", "SOLO", "DOUBLE", "SONG" } },
  { { "VOICE", "INPUT", "MIDI", "SPLIT", "MUTE", "SENDS" }, { "VOICE", "INPUT", "MIDI", "SPLIT", "SOLO", "SENDS" } },
  { { "ADD", "BACK", "CLEAR", "COPY", "PASTE", "STEPS" }, { "ADD", "BACK", "CLEAR", "COPY", "PASTE", "STEPS" } },
};
static pat2 pclip; static int pclip_ok;
static int muted(int v) { return pv[v * NVP + P_MUTE] > 0.5f; }
static int lit(int f)
{
  const step2 *s = cur(); switch (leaf()) {
  case 0: return shift ? (f == 4 ? keep[0] : f == 5 ? keep[1] : 0) : f == 4 ? muted(0) : f == 5 ? muted(1) : 0;
  case 1: case 2: case 3: return f == 5 ? muted(vo) : 0;
  case 4: return f == 1 ? dub[0] : f == 2 ? dub[1] : f == 4 ? muted(vo) : 0;
  case 5: return shift ? 0 : f == 0 ? (s->flags & S_ACC) != 0 : f == 1 ? (s->flags & S_SLIDE) != 0 : f == 2 ? (s->flags & S_TIE) != 0 : 0;
  case 6: return f == 1 ? pv[X_IN] > 0 : f == 2 ? pv[X_MIDIOUT] > 0.5f : f == 3 ? pv[X_SPLIT] > 0.5f : f == 4 ? muted(vo) : 0;
  default: return f == 0 ? nchain > 0 : 0; }
}
static void cyc(int i) { setp(i, (float)(((int)(pv[i] - PL[i].min + 0.5f) + 1) % PL[i].steps) + PL[i].min); }
static void soft(int f, int down)
{
  int l = leaf();
  if (l == 4 && (f == 1 || f == 2)) { int v = f - 1, i = v * NVP + P_DLY; if (down && !dub[v]) { dub_was[v] = pv[i]; dub[v] = 1; setp(i, 1); } else if (!down && dub[v]) { dub[v] = 0; setp(i, dub_was[v]); } return; }   /* DUB: while held, the voice goes into the echo */
  if (!down) return;
  if (l != 0 && l != 5 && l != 7 && f == 0) { vo ^= 1; return; }
  step2 *s = cur();
  switch (l) {
  case 0:
    if (!shift) { if (f == 0) new_idea(3); if (f == 1) vary(); if (f == 2) answer(); if (f == 3) undo(); if (f == 4) cyc(P_MUTE); if (f == 5) cyc(NVP + P_MUTE); }
    else { if (f == 0) new_idea(1); if (f == 1) new_idea(2); if (f == 2) { pclip = ED[slot]; pclip_ok = 1; } if (f == 3 && pclip_ok) { undo_mark(); ED[slot] = pclip; changed(); } if (f >= 4) { keep[f - 4] ^= 1; mark(); } }
    break;
  case 1: if (f == 1 || f == 2) set_sound(vo, (snd[vo] + (f == 1 ? e2_nsnd() - 1 : 1)) % e2_nsnd()); if (f == 3) cyc(vo * NVP + P_RANGE); if (f == 4) cyc(vo * NVP + P_ACCDEST); if (f == 5) { if (shift) solo(vo); else cyc(vo * NVP + P_MUTE); } break;
  case 2: if (f == 1) cyc(vo * NVP + P_RANGE); if (f == 2) cyc(vo * NVP + P_PWSRC); if (f == 3) cyc(vo * NVP + P_SUBSHAPE); if (f == 4) set_sound(vo, snd[vo]); if (f == 5) { if (shift) solo(vo); else cyc(vo * NVP + P_MUTE); } break;
  case 3: if (f == 1) cyc(vo * NVP + P_LSHAPE); if (f == 2) cyc(vo * NVP + P_VCA); if (f == 3) set_sound(vo, (snd[vo] + (shift ? e2_nsnd() - 1 : 1)) % e2_nsnd()); if (f == 4) set_sound(vo, snd[vo]); if (f == 5) { if (shift) solo(vo); else cyc(vo * NVP + P_MUTE); } break;
  case 4: if (f == 3) cyc(Q_DTIME); if (f == 4) { if (shift) solo(vo); else cyc(vo * NVP + P_MUTE); } if (f == 5) sub = 1; break;
  case 6: if (f == 1) cyc(X_IN); if (f == 2) cyc(X_MIDIOUT); if (f == 3) cyc(X_SPLIT); if (f == 4) { if (shift) solo(vo); else cyc(vo * NVP + P_MUTE); } if (f == 5) sub = 0; break;
  case 5:
    if (!shift) { if (f == 0) { s->flags ^= S_ACC; s->flags |= S_ON; changed(); } if (f == 1) { s->flags ^= S_SLIDE; changed(); } if (f == 2) { if (s->flags & S_TIE) s->flags = 0; else s->flags = S_TIE; changed(); } if (f == 3) vo ^= 1; if (f == 4) { int n = (sel[vo] / 16 + 1) * 16; sel[vo] = n < ln(vo)->len ? n : 0; } if (f == 5) sub = 1; }
    else { line2 *L = ln(vo); if (f == 0) { clip = *L; clip_ok = 1; } if (f == 1 && clip_ok) { undo_mark(); *L = clip; if (sel[vo] >= L->len) sel[vo] = 0; changed(); } if (f == 2) { undo_mark(); for (int i = 0; i < 64; i++) L->s[i].flags = 0; changed(); } if (f == 3) solo(vo); if (f == 4 && L->len <= 32) { undo_mark(); for (int i = 0; i < L->len; i++) L->s[L->len + i] = L->s[i]; L->len = (uint8_t)(L->len * 2); changed(); } if (f == 5) sub = 1; }
    break;
  default: if (f == 0 && nchain < 64) { chain[nchain++] = (uint8_t)slot; changed(); } if (f == 1 && nchain) { nchain--; changed(); } if (f == 2) { nchain = 0; changed(); } if (f == 3) { pclip = ED[slot]; pclip_ok = 1; } if (f == 4 && pclip_ok) { undo_mark(); ED[slot] = pclip; changed(); } if (f == 5) sub = 0; break;
  }
}
static int pidx(int k) { return k >= 100 && k < 200 ? vo * NVP + k - 100 : k; }
static float ac[8];
static int whole(int s, float d) { ac[s] += d; int n = (int)ac[s]; ac[s] -= (float)n; return n; }
static int lim(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static void note_step(int d) { step2 *s = cur(); if (!d) return; s->note = (uint8_t)lim(s->note + d, 12, 108); s->flags = (uint8_t)((s->flags | S_ON) & ~S_TIE); changed(); hear(s->note); }
static void knob(int k, float d)
{
  int slot8 = k + (shift ? 4 : 0), q = KN[leaf()][slot8];
  if (q >= 200) { int n = whole(slot8, q == Z_GATE || q == Z_VEL || q == Z_CHANCE ? d * 4 : d); if (!n) return; step2 *s = cur(); line2 *L = ln(vo);
    switch (q) { case Z_NOTE: note_step(n); return; case Z_GATE: s->gate = (uint8_t)lim(s->gate + n, 5, 100); break; case Z_VEL: s->vel = (uint8_t)lim(s->vel + n, 1, 127); break; case Z_REP: s->ratchet = (uint8_t)lim(s->ratchet + n, 1, 8); break; case Z_CHANCE: s->prob = (uint8_t)lim(s->prob + n, 0, 100); break;
      case Z_LEN: L->len = (uint8_t)lim(L->len + n, 1, 64); if (sel[vo] >= L->len) sel[vo] = L->len - 1; break; case Z_RATE: L->rate = (uint8_t)lim(L->rate + n, 0, 2); break; case Z_PAT: go_slot(slot + n + 8); return; default: return; } changed(); return; }
  int i = pidx(q); const vibe_param *p = &PL[i];
  if (p->steps > 1) { int n = whole(slot8, d); if (!n) return; if (i == X_STYLE) set_style(lim((int)pv[i] + n, 0, e2_nsty() - 1)); else if (i == X_KEY) set_key((int)pv[i] + n); else if (i == X_SCALE) set_scale((int)pv[i] + n); else setp(i, pv[i] + (float)n); return; }
  if (i == Q_BPM) { if (!a_host) setp(i, pv[i] + d); return; }
  if (i % NVP == P_TUNE && i < Q_BPM) { setp(i, pv[i] + d * 0.1f); return; }
  setp(i, pv[i] + d * (p->max - p->min) / 100.0f);
}

/* ---------------------------------------------------------------------------------------------- init */
static uint16_t STAGE[960 * 540];
static int crv(const char *tab, const char *card, float *pt, int max)
{
  int v = tab[0] == 'B', n = 48 < max ? 48 : max; const float *p = pv + v * NVP;
  if (card[0] == 'E') { float A = 0.05f + p[P_A] * 0.25f, D = 0.06f + p[P_D] * 0.34f, R = 0.05f + p[P_R] * 0.25f; for (int i = 0; i < n; i++) { float x = (float)i / (float)(n - 1), y; if (x < A) y = x / A; else if (x < 0.72f) y = p[P_S] + (1 - p[P_S]) * vd_exp2(-(x - A) / D * 5); else y = (p[P_S] + (1 - p[P_S]) * vd_exp2(-(0.72f - A) / D * 5)) * vd_exp2(-(x - 0.72f) / R * 5); pt[i] = vd_clamp(y, 0, 1); } return n; }
  for (int i = 0; i < n; i++) { float o = (float)i / (float)(n - 1) * 10 - p[P_CUT] * 10, y = o > 0 ? 1 - o * 0.42f : 0.62f - 0.12f * p[P_RES], r = o * 2.6f; y = (o > 0 ? y * 0.62f : y) + p[P_RES] * 0.42f * vd_exp2(-r * r); pt[i] = vd_clamp(y, 0, 1); } return n;
}
static const vibe_card CARDS[] = { { "IDEAS", 6, "ten styles, twelve keys, eight scales: NEW writes both lines" }, { "GROOVE", 6, 0 }, { "FILTER", 6, "24 dB ladder; it keeps its low end when the resonance is up" }, { "OSCILLATORS", 6, 0 }, { "ENVELOPE", 6, 0 }, { "LFO", 6, 0 }, { "ACCENT & GLIDE", 6, 0 }, { "MIX", 6, 0 }, { "SPACE", 6, 0 }, { "MOVEMENT", 6, "PUMP ducks both on the beat; B bends A: voice B moves the filter of voice A" }, { "INPUT", 6, "IN 1: DUCK - your kick ducks both voices; FILTER - your sound through voice A's filter, opened by its line" }, { "MIDI", 6, 0 }, { "OUTPUT", 6, "DARK FUNK DURCAL DESIGN - POLARIS SOUND LAB, MERIDA, YUCATAN - donate: PayPal drophlex@gmail.com" } };
void vibe_on_init(float sr)
{
  SR = sr; e2_init(sr); params_build(); planet_init();
  vibe_notes(VIBE_NOTES); vibe_params(PL, NPAR); vibe_param_groups(GR);
  vibe_editor_cards(CARDS, (int)(sizeof CARDS / sizeof CARDS[0])); vibe_editor_accent(ORA); vibe_editor_tab_color("A", ORA); vibe_editor_tab_color("B", ICE); vibe_editor_tab_color("SONG", 0xC9CED2);
  vibe_editor_curve("ENVELOPE", crv); vibe_editor_curve("FILTER", crv);
  for (int v = 0; v < 2; v++) { vibe_editor_control(v * NVP + P_CUT, VIBE_CTL_XY_X); vibe_editor_control(v * NVP + P_RES, VIBE_CTL_XY_Y); vibe_editor_control(v * NVP + P_PAN, VIBE_CTL_BIPOLAR); vibe_editor_control(v * NVP + P_TUNE, VIBE_CTL_BIPOLAR); vibe_editor_control(v * NVP + P_MUTE, VIBE_CTL_TOGGLE);
    vibe_param_help(v * NVP + P_ACCDEST, "What an accent does: opens the filter and gets louder, or only louder"); vibe_param_help(v * NVP + P_PWSRC, "What moves the pulse width: the LFO, your hand or the envelope"); vibe_param_help(v * NVP + P_LDELAY, "The LFO fades in after each new note"); }
  vibe_editor_control(X_STYLE, VIBE_CTL_MENU); vibe_editor_control(X_KEY, VIBE_CTL_MENU); vibe_editor_control(X_SCALE, VIBE_CTL_MENU); vibe_editor_control(Q_TRANSP, VIBE_CTL_BIPOLAR); vibe_editor_control(Q_DTIME, VIBE_CTL_MENU);
  vibe_param_help(Q_CROSS, "Voice B's saw moves voice A's filter: metal, bells, growl"); vibe_param_help(Q_AGE, "Small drifts of pitch and filter, as in an old machine");
  vibe_editor_button("IDEAS", "NEW", 1); vibe_editor_button("IDEAS", "VARY", 2); vibe_editor_button("IDEAS", "ANSWER", 3); vibe_editor_button("IDEAS", "UNDO", 4);
  vibe_clock_out(1); vibe_stage(STAGE, 960, 540, 0x0B0C0D, 0); vf_mode(VF_ON_HOLD); vf_clicks(1); vibe_extras_own(1);
  if (!load()) {   /* it plays at once: eight ideas, one in every pattern */
    static const uint8_t DEMO[8][3] = { { 2, 9, 7 }, { 0, 9, 12 }, { 7, 9, 31 }, { 5, 9, 5 }, { 8, 9, 18 }, { 6, 9, 44 }, { 1, 9, 23 }, { 9, 9, 3 } };
    for (int i = 0; i < 8; i++) for (int v = 0; v < 2; v++) e2_gen(&ED[i].l[v], v, DEMO[i][0], DEMO[i][1], 0, DEMO[i][2]);
    int b, s1, s2; float sg, pu; e2_sty(2, &b, &s1, &s2, &sg, &pu); seed = DEMO[0][2]; for (int i = 0; i < NPAR; i++) setp(i, PL[i].def); set_sound(0, s1); set_sound(1, 12); (void)s2; e2_answer(&ED[0].l[0], &ED[0].l[1], 1, 9, 0, 21); setp(Q_BPM, (float)b); setp(Q_SWING, sg); setp(Q_PUMP, pu); page = 0;
  }
  push(); vibe_label(VB_PLAY, "PLAY"); vibe_label(VB_STOP, "STOP"); vibe_label(VB_REC, "REC"); for (int k = 0; k < 6; k++) vibe_label(VB_K1 + k, PGN[k]);
}

/* ---------------------------------------------------------------------------------------------- events */
static void sel_go(int d) { int n = ln(vo)->len; sel[vo] = ((sel[vo] + d) % n + n) % n; }
static void step_tap(int v, int i, int acc) { line2 *L = ln(v); if (i < 0 || i >= L->len) return; step2 *s = &L->s[i]; vo = v; sel[v] = i; if (acc) { s->flags ^= S_ACC; s->flags |= S_ON; } else if (s->flags & (S_ON | S_TIE)) s->flags = 0; else { s->flags = S_ON; if (!s->vel) s->vel = 100; } changed(); }
static void pad(int i) { if (page == PG_SEQ && sub) { if (i < 8) go_slot(i); else if (nchain < 64) { chain[nchain++] = (uint8_t)(i - 8); changed(); } return; } int st = sel[vo] / 16 * 16 + i; if (st >= ln(vo)->len) return; if (page == PG_SEQ && st != sel[vo]) { sel[vo] = st; return; } step_tap(vo, st, shift); }
static void open_page(int p) { if (p == page && (p == PG_FX || p == PG_SEQ)) sub ^= 1; else sub = 0; page = p; mark(); }
#define LX0 14
#define LCW 28
static void touch(int x, int y)
{
  if (y < 28) { open_page(lim(x / 80, 0, 5)); return; }
  if (page == PG_PLAY) { if (y >= 34 && y < 62 && x < 200) { vo = 0; return; } if (y >= 62 && y < 90 && x < 200) { vo = 1; return; } if (y < 196 && x > 400) { play(!E2T.playing); return; } if (y < 196 && x > 210) { new_idea(3); return; } return; }
  if (y < 58) { if (x < 60) vo ^= 1; else if (x < 250) set_sound(vo, (snd[vo] + 1) % e2_nsnd()); else if (x < 380) { if (page == PG_FX || page == PG_SEQ) sub ^= 1; } else play(!E2T.playing); return; }
  if (leaf() == 7) { if (y >= 64 && y < 112) { int i = (x - 14) / 57; if (i >= 0 && i < 8) go_slot(i); } return; }
  if (y >= 62 && y < 162 && x >= LX0 && x < LX0 + 16 * LCW) { int st = sel[vo] / 16 * 16 + (x - LX0) / LCW; if (st >= ln(vo)->len) return; if (page == PG_SEQ && st == sel[vo]) step_tap(vo, st, 0); else { sel[vo] = st; if (page != PG_SEQ) { page = PG_SEQ; sub = 0; } } }
}
static void stage_ev(const vibe_event *e);
static void act(int id) { if (id == 1) new_idea(3); if (id == 2) vary(); if (id == 3) answer(); if (id == 4) undo(); }
void vibe_on_event(const vibe_event *e)
{
  if (push_due) push();
  if (help || about) { if (e->type == VIBE_EV_TOUCH && e->id == VIBE_TOUCH_DOWN) { help = about = 0; return; } if (e->type == VIBE_EV_BUTTON && e->down && (e->id == VB_HOME || e->id == VB_RETURN || e->id == VB_MENU)) { help = about = 0; return; } if (e->type != VIBE_EV_NOTE && e->type != VIBE_EV_PARAM && e->type != VIBE_EV_SAVE && e->type != VIBE_EV_TRANSPORT && e->type != VIBE_EV_STAGE) return; }
  int id; if (vf_event(e, &id) != VF_NO) return;
  switch (e->type) {
  case VIBE_EV_NOTE: {
    int n = lim(e->id, 0, 127); float v = e->value; if (e->down) held_n = n;
    if (e->down && rec) { line2 *L = ln(vo); step2 *s;
      if (E2T.playing) { static const float RT[3] = { 0.5f, 1, 2 }; float r = E2T.rel * RT[L->rate > 2 ? 1 : L->rate]; int i = E2T.now[vo]; if (i < 0) i = 0; if (r - (float)(int)r > 0.55f) i++; i %= L->len; s = &L->s[i]; sel[vo] = i; s->gate = 70; }      /* playing: the nearest step */
      else { s = cur(); }
      s->note = (uint8_t)n; s->flags = (uint8_t)(S_ON | (v > 0.92f ? S_ACC : 0)); s->vel = (uint8_t)lim((int)(v * 127), 1, 127); s->ratchet = 1; s->prob = 100; if (!s->gate) s->gate = 60; if (!E2T.playing) sel_go(1); changed(); }
    cmd(e->down ? C_ON : C_OFF, vo, n, v); break; }
  case VIBE_EV_PAD: if (e->down) pad(e->id & 15); break;
  case VIBE_EV_ENCODER:
    if (e->id <= VE_4) { knob(e->id - VE_1, e->value); break; }
    if (e->id == VE_A || e->id == VE_B) { static float a2[2]; int w = e->id == VE_B; if (shift) { setv(w ? P_RES : P_CUT, getv(w ? P_RES : P_CUT) + e->value * 0.01f); break; }
      a2[w] += e->value; int d = (int)a2[w]; a2[w] -= (float)d; if (!d) break;
      if (page == PG_SEQ && !sub) { if (w) note_step(d); else sel_go(d); } else if (w) set_sound(vo, ((snd[vo] + d) % e2_nsnd() + e2_nsnd()) % e2_nsnd()); else vo = d > 0 ? 1 : 0; break; }
    if (e->id == VE_DATA) { static float da; da += e->value; int d = (int)da; da -= (float)d; if (d) { if (leaf() == 7) go_slot(slot + d + 8); else step_idea(d); } }
    break;
  case VIBE_EV_BUTTON:
    if (e->id == VB_SHIFT) { shift = e->down; break; }
    if (e->id >= VB_F1 && e->id <= VB_F6) { soft(e->id - VB_F1, e->down); break; }
    if (!e->down) break;
    if (e->id >= VB_K1 && e->id <= VB_K6) open_page(e->id - VB_K1); else if (e->id == VB_LEFT) { sub = 0; page = (page + 5) % 6; } else if (e->id == VB_RIGHT) { sub = 0; page = (page + 1) % 6; }
    else if (e->id == VB_PLAY) play(!E2T.playing); else if (e->id == VB_STOP) { play(0); if (shift) cmd(C_PANIC, 0, 0, 0); } else if (e->id == VB_REC) rec = !rec;
    else if (e->id == VB_HOME) help = 1; else if (e->id == VB_MENU) about = 1; else if (e->id == VB_RETURN) { page = PG_PLAY; sub = 0; rec = 0; }
    else if (e->id == VB_ENTER || e->id == VB_DATA_PUSH) { if (leaf() == 5) step_tap(vo, sel[vo], 0); else if (leaf() == 7) { if (nchain < 64) { chain[nchain++] = (uint8_t)slot; changed(); } } else new_idea(3); }
    else if (e->id >= VB_X1 && e->id < VB_X1 + 4) { knob(e->id - VB_X1, 0); int q = KN[leaf()][e->id - VB_X1 + (shift ? 4 : 0)]; if (q < 200) { int i = pidx(q); if (i < NENG && i != Q_BPM) setp(i, PL[i].def); } }          /* an encoder pressed: its value back to the start */
    else if (e->id == VB_X1 + 4) { if (leaf() == 5) step_tap(vo, sel[vo], 0); else vo ^= 1; } else if (e->id == VB_X1 + 5) { if (leaf() == 5) step_tap(vo, sel[vo], 1); else set_sound(vo, snd[vo]); }
    else if (e->id == VB_OCT_DOWN) { int o = vibe_keys_octave_get(); if (o > 0) vibe_keys_octave(o - 1); } else if (e->id == VB_OCT_UP) { int o = vibe_keys_octave_get(); if (o < 7) vibe_keys_octave(o + 1); }
    break;
  case VIBE_EV_PARAM: if (e->id >= 0 && e->id < NPAR) { int i = e->id; float v = vd_clamp(e->value, PL[i].min, PL[i].max); if (i == X_STYLE) { if ((int)(v + 0.5f) != (int)pv[i]) set_style((int)(v + 0.5f)); } else if (i == X_KEY) set_key((int)(v + 0.5f)); else if (i == X_SCALE) { if ((int)(v + 0.5f) != (int)pv[i]) set_scale((int)(v + 0.5f)); } else { pv[i] = v; if (i < NENG) e2_set(i, v); if (i == Q_BPM) vibe_tempo_set(v); if (i == X_IN && v > 0) vibe_request(VIBE_REQ_AUDIO_INPUT); mark(); } } break;
  case VIBE_EV_EDITOR: act(e->id); break;
  case VIBE_EV_PEDAL: if (e->id == VIBE_PEDAL_SWITCH) { int l = page, s = sub; page = PG_FX; sub = 0; soft(1 + vo, e->down); page = l; sub = s; } else if (e->id == VIBE_PEDAL_EXPR) setv(P_CUT, e->value); break;
  case VIBE_EV_MIDI: if ((e->midi[0] & 0xF0) == 0xB0 && e->midi[1] == 1) setv(P_CUT, (float)e->midi[2] / 127.0f); break;
  case VIBE_EV_TOUCH: if (e->id == VIBE_TOUCH_DOWN) touch(VIBE_TOUCH_X(e), VIBE_TOUCH_Y(e)); break;
  case VIBE_EV_STAGE: stage_ev(e); break;
  case VIBE_EV_SAVE: save_now(); break;
  default: break; }
}

/* ---------------------------------------------------------------------------------------------- the audio flow */
static float sc_env, guard = 1, IB[VIBE_MAX_BLOCK]; static int host_was, own;
static inline float knee(float x) { const float t = 0.72f, room = 0.17f; float a = x < 0 ? -x : x; if (a <= t) return x; a = t + room * vd_tanh((a - t) / room); return x < 0 ? -a : a; }
void vibe_on_audio(const float *in, float *l, float *r, int n)
{
  int q = pat_req; if (q != pat_ack) { VIBE_ACQUIRE(); e2_patterns(XP, xchain, xn); VIBE_RELEASE(); pat_ack = q; }
  const vibe_transport_info *tp = vibe_transport(); int hp = tp->has && tp->playing;
  while (cr != cw) { VIBE_ACQUIRE(); cmd_t c = CQ[cr]; cr = (cr + 1) & 127;
    switch (c.c) { case C_PLAY: if (!hp) { e2_play(); own = 1; vibe_transport_out(1); } break; case C_STOP: if (!hp) { e2_stop(); if (own) vibe_transport_out(0); own = 0; } break; case C_SLOT: e2_slot(c.a); break; case C_ON: e2_live(c.a, 1, c.b, c.f); break; case C_OFF: e2_live(c.a, 0, c.b, 0); break; default: e2_panic(); } }
  if (hp) { float bpm = tp->bpm > 0 ? tp->bpm : pv[Q_BPM]; double p = tp->beat * 4; if (!host_was) { double f = p - (double)(long long)p; if (f > 0 && f < 0.12) p -= f; } e2_host(p, bpm, !host_was); host_was = 1; own = 0; }
  else if (host_was) { e2_stop(); e2_set(Q_BPM, pv[Q_BPM]); host_was = 0; }
  a_host = hp;
  e2_process(l, r, n);
  int m = (int)pv[X_IN];
  if (in && m) { float amt = pv[X_INAMT], pk = 0; if (m >= 2) e2_filter_in(in, IB, n, amt * 1.3f);
    for (int i = 0; i < n; i++) { float a = vd_absf(in[i]); if (a > pk) pk = a; sc_env += (a - sc_env) * (a > sc_env ? 0.02f : 0.0004f); float g = m & 1 ? 1 - amt * vd_clamp(sc_env * 4, 0, 1) : 1, o = m >= 2 ? IB[i] : 0, x = l[i] * g + o, y = r[i] * g + o, p = vd_maxf(vd_absf(x), vd_absf(y)), w = p > 0.72f ? 0.72f / p : 1; guard += (w - guard) * (w < guard ? 0.02f : 0.0003f); l[i] = knee(x * guard); r[i] = knee(y * guard); }
    a_in = pk > a_in ? pk : a_in * 0.95f; }
  int ne = e2_nev(), on = pv[X_MIDIOUT] > 0.5f, ch = (int)pv[X_MIDICH] - 1, spl = pv[X_SPLIT] > 0.5f; static int gate_n = -1;
  for (int k = 0; k < ne; k++) { int at, v; uint8_t st, d1, d2; e2_ev(k, &at, &st, &d1, &d2, &v); if (at >= n) at = n - 1; if (on) vibe_midi_send_at((uint8_t)(st | ((ch + (spl ? v : 0)) & 15)), d1, d2, at);
    if (st == 0x90) { int w = sw, nx = (w + 1) & 63; if (nx != srd) { SQ[w].v = (uint8_t)v; SQ[w].n = d1; SQ[w].acc = d2 > 114; SQ[w].k = E2T.k[v]; VIBE_RELEASE(); sw = nx; } if (!v) { vibe_cv_out(vd_clamp((float)(d1 - 24) / 12.0f, 0, 5)); vibe_gate_out(1); gate_n = d1; } }
    else if (!v && d1 == gate_n) { vibe_gate_out(0); gate_n = -1; } }
  e2_clear_ev();
}

/* ---------------------------------------------------------------------------------------------- drawing */
static void nname(int n, char *b) { char t[6]; strcpy(b, NN[(n % 12 + 12) % 12]); vg_itoa(n / 12 - 1, t); cat(b, t); }
static void ms(float s, char *b) { if (s < 1) { vg_itoa((int)(s * 1000 + 0.5f), b); cat(b, " ms"); } else { vg_ftoa(s, 1, b); cat(b, " s"); } }
static const char *up(const char *s) { static char B[2][24]; static int w; char *d = B[w ^= 1]; int i = 0; for (; s[i] && i < 23; i++) d[i] = s[i] >= 'a' && s[i] <= 'z' ? (char)(s[i] - 32) : s[i]; d[i] = 0; return d; }
static void fmt(int q, char *b)
{
  const step2 *s = cur(); char t[8];
  switch (q) { case Z_NOTE: if (s->flags & S_TIE) strcpy(b, "hold"); else if (s->flags & S_ON) nname(s->note, b); else strcpy(b, "-"); return; case Z_GATE: vg_itoa(s->gate, b); cat(b, "%"); return; case Z_VEL: vg_itoa(s->vel, b); return; case Z_REP: vg_itoa(s->ratchet, b); cat(b, "x"); return; case Z_CHANCE: vg_itoa(s->prob, b); cat(b, "%"); return;
    case Z_LEN: vg_itoa(ln(vo)->len, b); return; case Z_RATE: strcpy(b, ln(vo)->rate == 0 ? "half" : ln(vo)->rate == 2 ? "double" : "normal"); return; case Z_PAT: b[0] = (char)('A' + slot); b[1] = 0; return; default: break; }
  int i = pidx(q); float v = pv[i]; const vibe_param *p = &PL[i];
  if (p->choices) { strcpy(b, p->choices[lim((int)(v - p->min + 0.5f), 0, p->steps - 1)]); return; }
  if (i == Q_BPM) { vg_itoa((int)((a_host ? E2T.bpm : v) + 0.5f), b); return; }
  if (i == Q_TRANSP) { strcpy(b, v > 0 ? "+" : ""); vg_itoa((int)v, t); cat(b, t); return; }
  int k = i < Q_BPM ? i % NVP : -1;
  if (k == P_CUT) { float h = 16.35f * vd_exp2(v * 10); if (h < 1000) { vg_itoa((int)(h + 0.5f), b); cat(b, " Hz"); } else { vg_ftoa(h / 1000, 1, b); cat(b, " kHz"); } return; }
  if (k == P_TUNE) { strcpy(b, v > 0 ? "+" : ""); vg_ftoa(v, 1, t); cat(b, t); return; }
  if (k == P_A) { ms(0.0009f * vd_exp2(v * 11), b); return; } if (k == P_D) { ms(0.0065f * vd_exp2(v * 10) * 2.3f, b); return; } if (k == P_R) { ms(0.004f * vd_exp2(v * 9.5f) * 2.3f, b); return; }
  if (k == P_LRATE) { vg_ftoa(0.06f * vd_exp2(v * 8.8f), 1, b); cat(b, " Hz"); return; }
  if (k == P_PAN) { int x = (int)(v * 100 + (v > 0 ? 0.5f : -0.5f)); if (!x) strcpy(b, "centre"); else { vg_itoa(x < 0 ? -x : x, b); cat(b, x < 0 ? " L" : " R"); } return; }
  vg_itoa((int)(v * 100 + 0.5f), b);
}
static const char *qname(int q) { static const char *const Z[] = { "Note", "Length", "Force", "Repeat", "Chance", "Steps", "Speed", "Pattern", "" }; return q >= 200 ? Z[q - 200] : PL[pidx(q)].name; }
static float frac(int q) { const step2 *s = cur(); switch (q) { case Z_NOTE: return (float)(s->note - 12) / 96; case Z_GATE: return (float)s->gate / 100; case Z_VEL: return (float)s->vel / 127; case Z_REP: return (float)(s->ratchet - 1) / 7; case Z_CHANCE: return (float)s->prob / 100; case Z_LEN: return (float)(ln(vo)->len - 1) / 63; case Z_RATE: return (float)ln(vo)->rate / 2; case Z_PAT: return (float)slot / 7; default: break; } int i = pidx(q); return vd_clamp((pv[i] - PL[i].min) / (PL[i].max - PL[i].min), 0, 1); }
/* a 5 x 7 lamp display, dot by dot */
static const uint8_t DOTS[][8] = { { 'A', 14, 17, 17, 31, 17, 17, 17 }, { 'B', 30, 17, 17, 30, 17, 17, 30 }, { 'C', 14, 17, 16, 16, 16, 17, 14 }, { 'D', 30, 17, 17, 17, 17, 17, 30 }, { 'E', 31, 16, 16, 30, 16, 16, 31 }, { 'F', 31, 16, 16, 30, 16, 16, 16 }, { 'G', 14, 17, 16, 23, 17, 17, 14 }, { '#', 10, 10, 31, 10, 31, 10, 10 }, { '0', 14, 17, 19, 21, 25, 17, 14 }, { '1', 4, 12, 4, 4, 4, 4, 14 }, { '2', 14, 17, 1, 2, 4, 8, 31 }, { '3', 31, 2, 4, 2, 1, 17, 14 }, { '4', 2, 6, 10, 18, 31, 2, 2 }, { '5', 31, 16, 30, 1, 1, 17, 14 }, { '6', 6, 8, 16, 30, 17, 17, 14 }, { '7', 31, 1, 2, 4, 8, 8, 8 }, { '8', 14, 17, 17, 14, 17, 17, 14 }, { '9', 14, 17, 17, 15, 1, 2, 12 }, { '-', 0, 0, 0, 31, 0, 0, 0 } };
static void lamps(const char *s, int n, int x, int y, int u, uint32_t on, uint32_t off) { for (int c = 0; c < n; c++) { const uint8_t *g = 0; if (*s) { for (int i = 0; i < (int)(sizeof DOTS / 8); i++) if (DOTS[i][0] == (uint8_t)*s) g = DOTS[i] + 1; s++; } for (int r = 0; r < 7; r++) for (int i = 0; i < 5; i++) vg_rect(x + i * u, y + r * u, u - 1, u - 1, g && g[r] >> (4 - i) & 1 ? on : off); x += u * 6; } }
static void hazard(int x, int y, int w, int h, uint32_t a, uint32_t b, int move) { vg_rect(x, y, w, h, b); int p = h; for (int k = -h - p * 2 + move % (p * 2); k < w; k += p * 2) for (int r = 0; r < h; r++) { int x0 = x + k + h - r, x1 = x0 + p; if (x0 < x) x0 = x; if (x1 > x + w) x1 = x + w; if (x1 > x0) vg_rect(x0, y + r, x1 - x0, 1, a); } }
static void cut(int x, int y, int w, int h, int c, uint32_t col) { vg_rect(x, y, w, h - c, col); for (int i = 0; i < c; i++) vg_rect(x, y + h - c + i, w - i - 1, 1, col); }   /* a plate with its lower right corner cut */
/* the display's fonts have no accented capitals: drawn with an accent on top, so the credit stays exact */
static void text_es(const char *u, int x, int y, int font, uint32_t c, int align)
{
  char p[96]; int ac_[8], na = 0, j = 0; for (int i = 0; u[i] && j < 95; i++) { unsigned char a = (unsigned char)u[i], b = (unsigned char)u[i + 1]; if (a == 0xC3 && (b == 0x89 || b == 0x81)) { if (na < 8) ac_[na++] = j; p[j++] = b == 0x89 ? 'E' : 'A'; i++; } else p[j++] = (char)a; } p[j] = 0;
  int w = vg_text_width(p, font), x0 = align == VG_CENTER ? x - w / 2 : align == VG_RIGHT ? x - w : x; vg_text(p, x0, y, font, c, VG_LEFT);
  for (int k = 0; k < na; k++) { char pre[96]; int i = 0; for (; i < ac_[k]; i++) pre[i] = p[i]; pre[i] = 0; float cx = (float)(x0 + vg_text_width(pre, font)) + 4; vg_line(cx, (float)y, cx + 3, (float)y - 3, 1.5f, c); }
}
static void lane(int v, int x0, int y0, int cw_, int h, int big)
{
  const line2 *L = ln(v); int base = sel[v] / 16 * 16, lo = 127, hi = 0, here = E2T.playing && E2T.slot == slot ? E2T.now[v] : -1; uint32_t c = VCOL[v];
  for (int i = 0; i < L->len; i++) if (L->s[i].flags & S_ON) { if (L->s[i].note < lo) lo = L->s[i].note; if (L->s[i].note > hi) hi = L->s[i].note; } if (lo > hi) { lo = 36; hi = 48; } if (hi - lo < 12) { int m = (hi + lo) / 2; lo = m - 6; hi = m + 6; }
  int ph = big ? 24 : 15, font = big ? VG_BOLD : VG_SMALL;
  for (int k = 0; k < 16; k++) { int st = base + k, x = x0 + k * cw_; if (st >= L->len) { vg_rect(x + 1, y0 + h - 1, cw_ - 2, 1, LIN); continue; } const step2 *s = &L->s[st];
    vg_rect(x + 1, y0, cw_ - 2, h, st == here ? 0xB6B6B6 : k & 3 ? WEL : BEA); if (!(k & 3)) vg_rect(x + 1, y0, cw_ - 2, 2, INK); if (st == here) vg_rect(x + 1, y0 + h - 4, cw_ - 2, 4, INK);
    int row = s->flags & S_TIE ? -1 : (int)((float)(s->note - lo) / (float)(hi - lo) * (float)(h - ph - 14)), y = y0 + h - ph - 8 - row;
    if (s->flags & S_TIE) { int j = st; while (j > 0 && (L->s[j].flags & S_TIE)) j--; if (L->s[j].flags & S_ON) { y = y0 + h - ph - 8 - (int)((float)(L->s[j].note - lo) / (float)(hi - lo) * (float)(h - ph - 14)); vg_rect(x, y, cw_, ph, vg_mix(c, WEL, 0.35f)); } }
    else if (s->flags & S_ON) { int hold = st + 1 < L->len && (L->s[st + 1].flags & (S_SLIDE | S_TIE)), w = hold ? cw_ + 1 : lim((int)((float)(cw_ - 2) * (float)s->gate / 100), cw_ / 3, cw_ - 2); uint32_t q = s->prob < 100 ? vg_mix(WEL, c, 0.35f + (float)s->prob / 155) : c;
      if (s->flags & S_ACC) { int e = ph + (big ? 10 : 6); cut(x + 1, y - e + ph, w, e, big ? 8 : 5, q); } else vg_rect(x + 1, y, w, ph, q);
      if (s->ratchet > 1) for (int j = 1; j < s->ratchet; j++) vg_rect(x + 1 + j * w / s->ratchet, y - 1, big ? 2 : 1, ph + 2, WEL);
      if (big || cw_ >= 26) { char b[8]; nname(s->note, b); if (big || strlen(b) < 3) { if (w >= vg_text_width(b, font) + 2) vg_text(b, x + 3, y + (big ? 4 : 0), font, WHI, VG_LEFT); } }
      if (s->flags & S_SLIDE) vg_rect(x - (big ? 8 : 5), y0 + h - (big ? 8 : 7), cw_ - 2, big ? 3 : 2, c); }
    if (st == sel[v] && v == vo && (page == PG_SEQ || big)) vg_frame(x, y0 - 1, cw_, h + 2, 2, INK); }
}
static void lamp_notes(int x, int y, int u) { static char hn[2][6] = { "--", "--" }; for (int v = 0; v < 2; v++) { if (E2T.playing && E2T.now[v] >= 0) { const step2 *s = &ED[E2T.slot & 7].l[v].s[E2T.now[v] & 63]; if (s->flags & S_ON) nname(s->note + (int)pv[Q_TRANSP], hn[v]); } lamps(hn[v], 3, x, y + v * u * 10, u, vg_mix(0x26282A, VDARK[v], 0.45f + 0.55f * vd_minf(1, E2T.level[v] * 6)), 0x1A1C1E); } }
static const char *const HELP[] = { "A", "voice A or B", "B", "its sound", "DATA", "next line", "DATA push", "new idea", "ENC 1-4", "values shown", "SHIFT + ENC", "second row", "SHIFT + A", "cutoff", "SHIFT + B", "resonance", "SHIFT + F", "second job", "K5 again", "output", "K6 again", "song", "SEQ: A", "the step", "SEQ: B", "its note", "SEQ: DATA", "push: on / off", "PADS", "steps", "SHIFT + PAD", "accent", "KEYS", "play the voice", "REC", "keys write", "PLAY", "DAW leads", "MENU", "credits", "RETURN", "PLAY page", "ENTER held", "one knob" };
static void draw_about(void)
{
  vg_clear(NIG); hazard(0, 0, 480, 14, ORA, NIG, 0); vg_text("DFD ACID ENGINE", 220, 34, VG_BIG | VG_X2, WHI, VG_CENTER); vg_text("2", 410, 34, VG_BIG | VG_X2, ORA, VG_LEFT);
  vg_text("Version " VERSION ". Two voices that answer each other.", 240, 88, VG_SMALL, LIN, VG_CENTER);
  vg_text("DARK FUNK DURCAL DESIGN", 240, 118, VG_MED, WHI, VG_CENTER); vg_text("DESARROLLADO EN POLARIS SOUND LAB", 240, 138, VG_MED, WHI, VG_CENTER); text_es("M\xC3\x89RIDA, YUCAT\xC3\x81N, M\xC3\x89XICO", 240, 160, VG_MED, WHI, VG_CENTER);
  vg_text("Instagram @polaris.sound.lab     YouTube PolarisSoundLab", 240, 190, VG_SMALL, ICE, VG_CENTER);
  cut(80, 214, 320, 40, 12, ORA); vg_text("Donate - PayPal: drophlex@gmail.com", 236, 226, VG_BOLD, WHI, VG_CENTER);
  vg_text("Free and open source, GPL-3.0", 240, 268, VG_SMALL, LIN, VG_CENTER); vg_text("MENU or RETURN closes", 240, 292, VG_SMALL, DIM, VG_CENTER);
}
static void leds(void)
{
  static uint32_t pc[16]; static float pl[16]; static int ok, last[16], ll = -1; int base = sel[vo] / 16 * 16, l = leaf() * 2 + shift;
  for (int k = 0; k < 16; k++) { uint32_t c = 0; float g = 0;
    if (page == PG_SEQ && sub) { if (k < 8) { c = E2T.slot == k && E2T.playing ? WHI : ORA; g = k == slot ? 1 : 0.18f; } else { c = ICE; g = 0.18f; } }
    else { int st = base + k; if (st < ln(vo)->len) { const step2 *s = &ln(vo)->s[st]; if (s->flags & S_ON) { c = VDARK[vo]; g = s->flags & S_ACC ? 1 : 0.5f; } else if (s->flags & S_TIE) { c = VDARK[vo]; g = 0.22f; } if (E2T.playing && E2T.slot == slot && E2T.now[vo] == st) { c = WHI; g = 1; } else if (st == sel[vo] && page == PG_SEQ) { c = WHI; g = (vibe_frames() / (uint64_t)(SR * 0.25f)) & 1 ? 0.6f : 0.2f; } } }
    if (!ok || c != pc[k] || g != pl[k]) { vibe_led_pad(k, c, g); pc[k] = c; pl[k] = g; } }
  for (int j = 0; j < 14; j++) { int on = j < 6 ? lit(j) : j < 12 ? page == j - 6 : j == 12 ? E2T.playing : rec; if (ok && on == last[j]) continue; last[j] = on; vibe_led_button(j < 6 ? VB_F1 + j : j < 12 ? VB_K1 + j - 6 : j == 12 ? VB_PLAY : VB_REC, j < 12 && j >= 6 ? 0xE8EAEC : ORA, on ? 1 : 0.1f); }
  if (l != ll) { ll = l; for (int f = 0; f < 6; f++) vibe_label(VB_F1 + f, SOFT[leaf()][shift][f]); }
  ok = 1;
}
static void clock_tick(void) { planet_move((float)((double)vibe_frames() / (double)SR)); while (srd != sw) { VIBE_ACQUIRE(); snd_t s = SQ[srd]; srd = (srd + 1) & 63; if (!muted(s.v)) planet_note(s.v, s.n, s.acc, s.k); } if (E2T.playing && nchain) { int s = E2T.slot & 7; if (s != slot && page == PG_PLAY) { slot = s; for (int v = 0; v < 2; v++) if (sel[v] >= ln(v)->len) sel[v] = 0; } } }
void vibe_on_draw(uint16_t *fb)
{
  if (push_due) push(); if (save_due && vibe_frames() >= save_at) save_now(); clock_tick(); leds(); int L = leaf(); char b[48];
  for (int k = 0; k < 4; k++) { int q = KN[L][k + (shift ? 4 : 0)]; if (q != Z_NONE) vibe_led_ring(VE_1 + k, frac(q), q < 200 && PL[pidx(q)].min < 0); }
  if (shift) { vibe_led_ring(VE_A, getv(P_CUT), 0); vibe_led_ring(VE_B, getv(P_RES), 0); } else if (L == 5) { vibe_led_ring(VE_A, ln(vo)->len > 1 ? (float)sel[vo] / (float)(ln(vo)->len - 1) : 0, 0); vibe_led_ring(VE_B, frac(Z_NOTE), 0); } else { vibe_led_ring(VE_A, (float)vo, 0); vibe_led_ring(VE_B, (float)snd[vo] / (float)(e2_nsnd() - 1), 0); }
  if (help) { strcpy(b, PGN[page]); cat(b, sub ? (page == PG_FX ? " / OUTPUT" : " / SONG") : ""); vg_controls(b, HELP, (int)(sizeof HELP / sizeof HELP[0] / 2)); return; } if (about) { draw_about(); return; }
  int mv = E2T.playing ? (int)(vibe_frames() / (uint64_t)(SR / 24)) : 0;
  if (page == PG_PLAY) {
    planet_draw(fb, 480, 320, 0, 200, ED, pv);
    for (int v = 0; v < 2; v++) { int y = 36 + v * 28, m = muted(v); uint32_t c = m ? 0x55595C : VDARK[v]; if (v == vo) cut(10, y, 20, 24, 6, c); vg_text(v ? "B" : "A", 20, y + 4, VG_BOLD, v == vo ? (m ? WHI : v ? NIG : WHI) : c, VG_CENTER); vg_text(e2_snd_name(snd[v]), 38, y + 1, VG_BIG, m ? 0x55595C : v == vo ? WHI : LIN, VG_LEFT); if (keep[v]) vg_text("KEPT", 38 + vg_text_width(e2_snd_name(snd[v]), VG_BIG) + 8, y + 6, VG_SMALL, c, VG_LEFT); }
    vg_text(STYN[(int)pv[X_STYLE]], 12, 152, VG_BIG, WHI, VG_LEFT); strcpy(b, "Line "); { char t[8]; vg_itoa(seed, t); cat(b, t); } cat(b, "   Pattern "); { char t[2] = { (char)('A' + slot), 0 }; cat(b, t); } vg_text(b, 12, 178, VG_SMALL, LIN, VG_LEFT);
    lamp_notes(420, 38, 3);
  } else {
    vg_clear(PAP); cut(12, 33, 24, 25, 7, VCOL[vo]); vg_text(vo ? "B" : "A", 23, 38, VG_BOLD, WHI, VG_CENTER); vg_text(e2_snd_name(snd[vo]), 46, 34, VG_BIG, INK, VG_LEFT); if (muted(vo)) hazard(46, 57, vg_text_width(e2_snd_name(snd[vo]), VG_BIG), 3, ORA, PAP, 0);
    if (page == PG_FX) vg_text(sub ? "OUTPUT" : "SENDS", 330, 39, VG_BOLD, DIM, VG_CENTER); else if (page == PG_SEQ && sub) vg_text("SONG", 330, 39, VG_BOLD, DIM, VG_CENTER);
    else if (page == PG_SEQ) { char t[8]; strcpy(b, "Step "); vg_itoa(sel[vo] + 1, t); cat(b, t); cat(b, " / "); vg_itoa(ln(vo)->len, t); cat(b, t); vg_text(b, 330, 39, VG_BOLD, DIM, VG_CENTER); } else { vg_text(e2_snd_group(snd[vo]), 330, 39, VG_BOLD, DIM, VG_CENTER); }
    if (L == 7) {   /* the eight patterns, and the song as a row of them */
      for (int i = 0; i < 8; i++) { int x = 14 + i * 57, on = i == slot, pl = E2T.playing && E2T.slot == i; if (on) cut(x, 66, 52, 46, 12, INK); else vg_rect(x, 66, 52, 46, WEL); char t[2] = { (char)('A' + i), 0 }; vg_text(t, x + 26, 77, VG_BIG, on ? WHI : INK, VG_CENTER); if (pl) hazard(x, 108, 40, 5, ORA, on ? INK : WEL, mv); }
      if (!nchain) vg_text("Tap a pattern to hear it next. ADD puts it in the song.", 14, 128, VG_SMALL, DIM, VG_LEFT);
      int f = nchain > 20 ? (E2T.playing ? lim(E2T.chain_at - 10, 0, nchain - 20) : nchain - 20) : 0; for (int i = 0; i < 20 && f + i < nchain; i++) { int c = chain[f + i], at = E2T.playing && E2T.chain_at == f + i; char t[2] = { (char)('A' + c), 0 }; vg_rect(14 + i * 23, 124, 21, 28, at ? ORA : BEA); vg_text(t, 24 + i * 23, 131, VG_BOLD, at ? WHI : INK, VG_CENTER); }
    } else lane(vo, LX0, 64, LCW, 96, 0);
    vg_rect(12, 168, 456, 2, INK);
  }
  /* the tabs and the transport */
  if (page != PG_PLAY) vg_rect(0, 0, 480, 28, NIG);
  for (int p = 0; p < 6; p++) { if (p == page) cut(p * 80, 0, 78, 28, 8, ORA); vg_text(PGN[p], p * 80 + 39, 6, VG_BOLD, p == page ? WHI : 0xA8ADB1, VG_CENTER); }
  { char t[8]; int dark = page == PG_PLAY, y = dark ? 172 : 34; vg_itoa((int)((a_host ? E2T.bpm : pv[Q_BPM]) + 0.5f), t); vg_text(t, 408, dark ? 172 : 34, VG_BIG, dark ? WHI : INK, VG_RIGHT); if (a_host) vg_text("DAW", 372, y + 5, VG_SMALL, dark ? ICE : SLA, VG_RIGHT); if (E2T.playing) hazard(416, y + 2, 52, 20, ORA, NIG, mv); else { vg_rect(416, y + 2, 52, 20, dark ? 0x26282A : BEA); vg_text("STOP", 442, y + 4, VG_BOLD, dark ? LIN : DIM, VG_CENTER); } if (rec) { vg_rect(416, y + 2, 52, 20, 0xE4002B); vg_text("REC", 442, y + 4, VG_BOLD, WHI, VG_CENTER); } }
  if (page == PG_PLAY) vg_rect(0, 200, 480, 120, PAP);
  /* four values; SHIFT brings the second row up */
  uint32_t c = page == PG_PLAY || L >= 6 ? INK : VCOL[vo]; int y0 = page == PG_PLAY ? 203 : 174;
  for (int k = 0; k < 4; k++) { int x = 12 + k * 116, q = KN[L][k + (shift ? 4 : 0)], q2 = KN[L][k + (shift ? 0 : 4)]; char v[32];
    vg_text(qname(q), x, y0, VG_SMALL, DIM, VG_LEFT); fmt(q, v); vg_text(v, x, y0 + 15, vg_text_width(v, VG_BIG) > 108 ? VG_MED : VG_BIG, INK, VG_LEFT);
    float f = frac(q); int by = y0 + 43, bp = q < 200 && PL[pidx(q)].min < 0, w = (int)(f * 96); vg_rect(x, by, 104, 5, WEL); if (bp) { int a = w < 48 ? w : 48; vg_rect(x + a + 4, by, w < 48 ? 48 - w : w - 48, 5, c); } else vg_rect(x, by, w + 4, 5, c); vg_tri((float)(x + w), (float)by - 4, (float)(x + w + 9), (float)by - 4, (float)(x + w + 9), (float)by + 9, INK); vg_rect(x + w + 6, by - 4, 3, 13, INK);
    if (q2 != Z_NONE) { if (page == PG_PLAY) { fmt(q2, v); int n = vg_text(qname(q2), x, y0 + 56, VG_SMALL, DIM, VG_LEFT); vg_text(v, x + n + 5, y0 + 56, VG_SMALL, INK, VG_LEFT); } else { fmt(q2, v); vg_text(qname(q2), x, y0 + 62, VG_SMALL, DIM, VG_LEFT); vg_text(v, x, y0 + 78, VG_BOLD, INK, VG_LEFT); } } }
  /* the soft keys: a strip, the corner is cut where one leads somewhere new */
  vg_rect(0, 282, 480, 38, NIG); for (int f = 0; f < 6; f++) { int on = lit(f), hot = page == PG_PLAY && !shift && !f; if (hot) cut(f * 80, 282, 78, 38, 11, ORA); else if (on) hazard(f * 80 + 8, 312, 62, 5, ORA, NIG, 0); if (f) vg_rect(f * 80 - 1, 292, 1, 18, 0x3A3D40); vg_text(SOFT[L][shift][f], f * 80 + 39, 293, VG_BOLD, hot || on ? WHI : LIN, VG_CENTER); }
  if (pv[X_IN] > 0) { int h = (int)(vd_clamp(a_in, 0, 1) * 96); vg_rect(474, 64, 4, 96, page == PG_PLAY ? 0x26282A : WEL); vg_rect(474, 160 - h, 4, h, SLA); }
  vf_begin(); for (int k = 0; k < 4; k++) vf_encoder(VE_1 + k, 8 + k * 116, y0 - 2, 112, 280 - y0); for (int f = 0; f < 6; f++) vf_key(VB_F1 + f, f * 80, 283, 79, 36); vf_end(ORA);
}

/* ---------------------------------------------------------------------------------------------- the stage */
#define SH 236
#define SLX 76
#define SCW 54
static const char *const SBT[7] = { "PLAY", "NEW IDEA", "VARY", "ANSWER", "UNDO", "MUTE A", "MUTE B" };
static const int SBX[8] = { 0, 112, 260, 348, 456, 544, 640, 736 };
static int drag, dx0, dy0; static float dc, dr_; static uint64_t xy_until;
void vibe_on_stage(uint16_t *fb, int w, int h)
{
  (void)w; (void)h; char b[48]; clock_tick(); planet_draw(fb, 960, 540, 1, SH, ED, pv);
  for (int i = 0; i < 3; i++) { if (i == 2) cut(24 + i * 34, 22, 31, 34, 9, ORA); else vg_rect(24 + i * 34, 22, 31, 34, ORA); vg_text(i == 1 ? "F" : "D", 39 + i * 34, 28, VG_BIG, WHI, VG_CENTER); }
  vg_text("ACID", 22, 58, VG_HUGE, WHI, VG_LEFT); { int n = vg_text("ENGINE", 22, 112, VG_HUGE, WHI, VG_LEFT); vg_text("2", 22 + n + 12, 112, VG_HUGE, ORA, VG_LEFT); }
  text_es("DARK FUNK DURCAL DESIGN \xC2\xB7 POLARIS SOUND LAB \xC2\xB7 M\xC3\x89RIDA, YUCAT\xC3\x81N", 24, 192, VG_SMALL, LIN, VG_LEFT); vg_text("Drag across the planet: cutoff and resonance", 24, 211, VG_SMALL, 0x7D8287, VG_LEFT);
  lamp_notes(852, 22, 5); { char t[8]; vg_itoa((int)((a_host ? E2T.bpm : pv[Q_BPM]) + 0.5f), t); vg_text(t, 940, 168, VG_BIG | VG_X2, WHI, VG_RIGHT); vg_text(a_host ? "BPM, the DAW leads" : "BPM", 940, 216, VG_SMALL, LIN, VG_RIGHT); }
  if (drag == 1 || vibe_frames() < xy_until) { float x = getv(P_CUT) * 960, y = SH - getv(P_RES) * SH; vg_line(x, 0, x, SH, 1, VDARK[vo]); vg_line(0, y, 960, y, 1, VDARK[vo]); fmt(V(P_CUT), b); vg_text(b, (int)x + (x > 820 ? -10 : 10), 8, VG_BIG, WHI, x > 820 ? VG_RIGHT : VG_LEFT); strcpy(b, "Resonance "); { char t[8]; vg_itoa((int)(getv(P_RES) * 100 + 0.5f), t); cat(b, t); } vg_text(b, 330, (int)vd_clamp(y + 4, 4, SH - 20), VG_BOLD, WHI, VG_LEFT); }
  vg_rect(0, SH, 960, 540 - SH, PAP);
  for (int v = 0; v < 2; v++) { int y = SH + 10 + v * 102; vg_text(v ? "B" : "A", 24, y + 18, VG_HUGE, muted(v) ? LIN : VCOL[v], VG_LEFT); vg_text(e2_snd_name(snd[v]), SLX, y - 4, VG_MED, INK, VG_LEFT); if (v == vo) vg_rect(SLX, y + 13, vg_text_width(e2_snd_name(snd[v]), VG_MED), 2, VCOL[v]); fmt(V(P_CUT), b); { int o = vo; vo = v; fmt(V(P_CUT), b); vo = o; } vg_text("Cutoff", 846, y - 4, VG_SMALL, DIM, VG_RIGHT); vg_text(b, 854, y - 4, VG_BOLD, INK, VG_LEFT); lane(v, SLX, y + 20, SCW, 74, 1); }
  for (int i = 0; i < e2_nsty(); i++) { int x = 24 + i * 92, on = i == (int)pv[X_STYLE]; vg_text(STYN[i], x, 450, VG_MED, on ? INK : DIM, VG_LEFT); if (on) hazard(x, 470, vg_text_width(STYN[i], VG_MED), 6, ORA, PAP, E2T.playing ? (int)(vibe_frames() / (uint64_t)(SR / 24)) : 0); }
  vg_rect(0, 486, 960, 54, NIG); for (int k = 0; k < 7; k++) { int x = SBX[k], n = SBX[k + 1] - x, on = k == 0 ? E2T.playing : k >= 5 ? muted(k - 5) : 0; if (!k) { if (on) hazard(0, 486, n, 54, ORA, 0xB82C00, (int)(vibe_frames() / (uint64_t)(SR / 60))); else cut(0, 486, n, 54, 16, ORA); } else if (on) hazard(x + 10, 530, n - 20, 5, ORA, NIG, 0); vg_text(k == 0 && on ? "STOP" : SBT[k], x + n / 2, 502, VG_BIG, k == 0 || k == 1 || on ? WHI : LIN, VG_CENTER); }
  for (int i = 0; i < 8; i++) { int x = 748 + i * 25, on = i == slot, pl = E2T.playing && E2T.slot == i; if (on) vg_rect(x, 496, 23, 34, WHI); char t[2] = { (char)('A' + i), 0 }; vg_text(t, x + 11, 505, VG_BOLD, on ? NIG : pl ? ORA : LIN, VG_CENTER); if (pl) vg_rect(x, 530, 23, 3, ORA); }
}
static void stage_ev(const vibe_event *e)
{
  int x = VIBE_STAGE_X(e), y = VIBE_STAGE_Y(e), v = y >= SH + 108; line2 *L = ln(v); int la = y >= SH + 26 + v * 102 && y < SH + 108 + v * 102 && x >= SLX && x < SLX + 16 * SCW, st = sel[v] / 16 * 16 + (x - SLX) / SCW;
  if (e->id == VIBE_STAGE_UP) { drag = 0; xy_until = vibe_frames() + (uint64_t)SR; return; }
  if (e->id == VIBE_STAGE_WHEEL) { if (la && st < L->len) { step2 *s = &L->s[st]; vo = v; sel[v] = st; s->note = (uint8_t)lim(s->note + (e->value > 0 ? 1 : -1), 12, 108); s->flags = (uint8_t)((s->flags | S_ON) & ~S_TIE); changed(); hear(s->note); } else if (y < SH) { setv(P_CUT, getv(P_CUT) + e->value * 0.015f); xy_until = vibe_frames() + (uint64_t)SR; } return; }
  if (e->id == VIBE_STAGE_DOWN) {
    if (y < SH) { if (x > 840 && y > 170) return; drag = 1; dx0 = x; dy0 = y; dc = getv(P_CUT); dr_ = getv(P_RES); return; }
    if (la) { if (st < L->len) step_tap(v, st, (e->midi[1] & (VIBE_STAGE_MOD_SHIFT | VIBE_STAGE_MOD_RIGHT)) != 0); return; }
    if (y < SH + 206) { if (x >= SLX && x < 300 && y < SH + 26 + v * 102) set_sound(v, (snd[v] + 1) % e2_nsnd()); vo = v; return; }
    if (y < 484) { int i = (x - 24) / 92; if (i >= 0 && i < e2_nsty()) set_style(i); return; }
    if (x >= 748) { int i = (x - 748) / 25; if (i < 8) go_slot(i); return; }
    for (int k = 0; k < 7; k++) if (x >= SBX[k] && x < SBX[k + 1]) { if (!k) play(!E2T.playing); else if (k < 5) act(k); else cyc((k - 5) * NVP + P_MUTE); return; } }
  if (e->id == VIBE_STAGE_MOVE && drag) { setv(P_CUT, dc + (float)(x - dx0) / 700); setv(P_RES, dr_ - (float)(y - dy0) / 260); }
}
