/* DFD ACID ENGINE 2 · the C face of the engine (engine/mizar.h, the same file as the web version, the plug-in and the FM-1's model) */
#ifndef DFD2_ENGINE_H
#define DFD2_ENGINE_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif
enum { P_RANGE, P_TUNE, P_SAW, P_PULSE, P_PW, P_PWSRC, P_SUB, P_SUBSHAPE, P_NOISE, P_CUT, P_RES, P_ENV, P_FLFO, P_KEYF, P_DRIVE,
  P_A, P_D, P_S, P_R, P_VCA, P_LRATE, P_LDELAY, P_LSHAPE, P_PLFO, P_PORTA, P_ACC, P_ACCDEST, P_CHOR, P_DLY, P_REV, P_PAN, P_LEVEL, P_MUTE, NVP };
enum { Q_BPM = NVP * 2, Q_SWING, Q_TRANSP, Q_CROSS, Q_DTIME, Q_DFB, Q_DTONE, Q_RSIZE, Q_PUMP, Q_AGE, Q_WARM, Q_VOL, NENG };
enum { S_ON = 1, S_ACC = 2, S_SLIDE = 4, S_TIE = 8 };
typedef struct { uint8_t note, flags, gate, vel, ratchet, prob, r0, r1; } step2;
typedef struct { uint8_t len, rate, r[6]; step2 s[64]; } line2;
typedef struct { line2 l[2]; } pat2;
void e2_init(float sr);
void e2_def(int i, const char **id, float *lo, float *hi, float *def, int *steps);
void e2_set(int i, float v);                       /* any flow: one 32-bit float */
/* the audio flow only */
void e2_patterns(const pat2 *p, const uint8_t *chain, int nchain);
void e2_play(void); void e2_stop(void); void e2_slot(int s);
void e2_host(double p16, float bpm, int start);    /* the host plays: be here */
void e2_live(int voice, int on, int note, float vel); void e2_panic(void);
void e2_process(float *l, float *r, int n);        /* n <= 256 */
void e2_filter_in(const float *in, float *out, int n, float amt); /* IN 1 through voice A's filter, opened by voice A */
int  e2_nev(void); void e2_ev(int k, int *at, uint8_t *st, uint8_t *d1, uint8_t *d2, int *ch); void e2_clear_ev(void);
/* what the screen shows: written by the audio, read by the drawing */
typedef struct { volatile int playing, slot, chain_at, now[2], k[2]; volatile float rel, level[2], cut[2], bpm; } e2_tele;
extern e2_tele E2T;
/* the control flow: sounds and ideas */
int e2_nsnd(void); const char *e2_snd_name(int i); const char *e2_snd_group(int i); void e2_sound(float *p, int voice, int i);
int e2_nsty(void); const char *e2_sty_name(int i); void e2_sty(int i, int *bpm, int *s1, int *s2, float *swing, float *pump);
const char *e2_scale_name(int i); int e2_in_scale(int s, int pc);
void e2_gen(line2 *l, int voice, int sty, int key, int sc, uint32_t seed);
void e2_answer(const line2 *a, line2 *b, int voice, int key, int sc, uint32_t seed);
void e2_vary(line2 *l, int key, int sc, uint32_t seed, int amount);
#ifdef __cplusplus
}
#endif
#endif
