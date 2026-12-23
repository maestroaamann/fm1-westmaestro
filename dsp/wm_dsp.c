/* SPDX-License-Identifier: MPL-2.0 */
/* WestMaestro DSP engine:
 *   - 6-voice West-Coast Buchla 259 Complex Oscillator + 5-Stage Sinusoidal Wavefolder
 *   - Through-Zero Linear FM + Balanced Ring Modulation + Symmetry Bias + Pure Sub Sine
 *   - Buchla 292 Dual-Stage CdS Vactrol Low-Pass Gate (BOTH / LPF / VCA)
 *   - Buchla 281 Dual Function Generators (Pluck Strike / Gate ASR + Timbre Envelope)
 *   - Buchla 266 Source of Uncertainty (smooth fluctuating random voltage)
 *   - Feedback-free Stereo Chorus (4 modes), Analog BBD Delay, and Spring/Room/Hall Reverb
 *
 * Compiled at -O2 (fm1.toml: o2 = ["dsp/wm_dsp.c"]).
 * Hot per-sample inner loop runs from SRAM (PLAT_RAM_CODE) with ZERO XIP calls,
 * ZERO floating-point divisions, and ZERO runtime integer modulo. Instant boot (<0.1 ms). */

#include <stdint.h>
#include "plat.h"
#include "fastmath.h"
#include "wm_dsp.h"

#define WM_SR       44117.6f
#define WM_INV_SR   (1.0f / WM_SR)

#define CHR_LEN     2048u
#define CHR_MASK    (CHR_LEN - 1u)
#define DLY_LEN     16384u
#define DLY_MASK    (DLY_LEN - 1u)

/* Exact unity-gain Schroeder/Dattorro reverb tank (~32 KB float in PLAT_POOL) */
#define RV_AP1 149u
#define RV_AP2 113u
#define RV_AP3 367u
#define RV_AP4 271u
#define RV_LA1 643u
#define RV_LD1 1597u
#define RV_LA2 787u
#define RV_LD2 1217u
#define RV_RA1 691u
#define RV_RD1 1487u
#define RV_RA2 839u
#define RV_RD2 1151u

static float   chr_l[CHR_LEN] PLAT_POOL;
static float   chr_r[CHR_LEN] PLAT_POOL;
static int16_t dly_l[DLY_LEN] PLAT_POOL;
static int16_t dly_r[DLY_LEN] PLAT_POOL;

static float rv_ap1[RV_AP1] PLAT_POOL;
static float rv_ap2[RV_AP2] PLAT_POOL;
static float rv_ap3[RV_AP3] PLAT_POOL;
static float rv_ap4[RV_AP4] PLAT_POOL;
static float rv_la1[RV_LA1] PLAT_POOL;
static float rv_ld1[RV_LD1] PLAT_POOL;
static float rv_la2[RV_LA2] PLAT_POOL;
static float rv_ld2[RV_LD2] PLAT_POOL;
static float rv_ra1[RV_RA1] PLAT_POOL;
static float rv_rd1[RV_RD1] PLAT_POOL;
static float rv_ra2[RV_RA2] PLAT_POOL;
static float rv_rd2[RV_RD2] PLAT_POOL;

/* 16 musical harmonic & West-Coast inharmonic modulator ratios */
static const float WM_RATIOS[WM_NRATIOS] = {
    0.50f,  0.75f,  1.00f,  1.4142f,
    1.50f,  2.00f,  2.4142f, 2.756f,
    3.00f,  3.50f,  4.00f,  4.71f,
    5.00f,  5.404f, 6.00f,  7.00f
};

enum {
    ENV_IDLE = 0,
    ENV_ATK,
    ENV_DEC,
    ENV_SUS,
    ENV_REL
};

typedef struct {
    int32_t  note;
    uint32_t age;
    uint8_t  active;
    uint8_t  gate;
    uint8_t  held;
    uint8_t  vel;
    uint8_t  prs;
    uint8_t  amp_st;
    uint8_t  timb_st;
    float    vel_f;
    float    pitch_cur;
    float    pitch_tgt;
    /* Complex Oscillator phases */
    float    ph_car;
    float    ph_mod;
    float    ph_sub;
    /* 281 Function Generators & 292 Dual-Stage Vactrol */
    float    amp_env;
    float    timb_env;
    float    vact_fast;                 /* fast CdS response */
    float    vact_slow;                 /* lingering organic CdS phosphor tail */
    /* 292 12 dB/oct Vactrol SVF Low-Pass state */
    float    svf_lp;
    float    svf_bp;
    /* Block-rate scalars */
    float    inc_car;
    float    inc_mod;
    float    inc_sub;
    float    fold_base;                 /* 0..1 */
    float    fold_env_d;                /* 0..1 */
    float    fm_base;                   /* 0..1 */
    float    lpg_offs_f;                /* base cutoff */
    float    lpg_q;                     /* SVF damping */
    float    amp_scale;
    float    pan_l, pan_r;
} wm_voice_t;

typedef struct {
    uint32_t chr_wr;
    float    chr_ph_a, chr_ph_b;
    float    chr_lp_l, chr_lp_r;
    uint32_t dly_wr;
    float    dly_lp_l, dly_lp_r;
    float    dly_time_sm;
    uint32_t rv_i1, rv_i2, rv_i3, rv_i4;
    uint32_t rv_la1, rv_ld1, rv_la2, rv_ld2;
    uint32_t rv_ra1, rv_rd1, rv_ra2, rv_rd2;
    float    rv_lpf_l, rv_lpf_r, rv_l_out, rv_r_out;
    float    dc_xl, dc_yl, dc_xr, dc_yr;
} wm_fx_t;

typedef struct {
    uint32_t n;
    uint8_t  mod_wave;
    uint8_t  lpg_mode;
    uint8_t  strike_mode;
    uint8_t  chr_on;
    uint8_t  rev_on;
    /* 259 Complex Osc & Wavefolder */
    float    sym;                       /* -0.55 .. +0.55 */
    float    ring_mod;                  /* 0 .. 1 */
    float    sub_lvl;                   /* 0 .. 1 */
    /* 292 Vactrol physics */
    float    vact_atk;
    float    vact_dec_fast;
    float    vact_dec_slow;
    float    vact_ring_w;               /* 0 .. 0.65 blend of slow vactrol tail */
    /* 281 Function Generators */
    float    amp_atk, amp_dec, amp_sus, amp_rel;
    float    timb_atk, timb_dec, timb_sus;
    /* Chorus */
    float    chr_inc_a, chr_inc_b;
    float    chr_base_l, chr_base_r;
    float    chr_dep_a, chr_dep_b;
    float    chr_wet, chr_cross;
    /* Analog BBD Delay */
    float    dly_tgt, dly_fb, dly_mix;
    /* Spring / Room / Hall Reverb (exact unity-gain allpasses!) */
    float    rev_decay, rev_damp, rev_diff, rev_mix;
    /* Master gain */
    float    master_tgt;
} wm_block_t;

static wm_voice_t  voices[WM_VOICES];
static wm_fx_t     fx;
static wm_preset_t cur_p;
static wm_meter_t  meter;

static uint32_t voice_clock;
static float    lfo_ph;
static float    uncert_cur, uncert_tgt;
static uint32_t uncert_rng = 0x25929281u;
static float    bend_semi;
static float    mod_wheel;
static float    chan_prs;
static uint8_t  sustain_down;
static uint8_t  g_bend_range = 2u;
static uint8_t  g_vel_curve  = 1u;
static uint8_t  g_prs_dest   = 1u;
static float    gain_now;

/* Built-in West-Coast Buchla Krell / Pluck Showcase Demo */
typedef struct { uint8_t len; uint8_t n[3]; uint8_t vel; } demo_step_t;
static const demo_step_t DEMO_SEQ[12] = {
    { 2, { 48, 55, 64 }, 104 }, /* C + G + E */
    { 1, { 67,  0,  0 },  92 }, /* G */
    { 1, { 72,  0,  0 },  88 }, /* C5 */
    { 2, { 50, 57, 62 },  98 }, /* D + A + D */
    { 1, { 69,  0,  0 },  90 }, /* A */
    { 1, { 64,  0,  0 },  86 }, /* E */
    { 2, { 45, 52, 60 }, 102 }, /* A + E + C */
    { 1, { 67,  0,  0 },  94 }, /* G */
    { 1, { 71,  0,  0 },  88 }, /* B */
    { 2, { 41, 48, 57 }, 100 }, /* F + C + A */
    { 1, { 62,  0,  0 },  92 }, /* D */
    { 1, { 64, 67,  0 },  96 }  /* E + G */
};

static uint8_t  demo_on;
static uint32_t demo_step;
static uint32_t demo_samples;
static uint8_t  demo_held[3];

/* ------------------------------------------- ultra-fast SRAM inline helpers --- */

static inline __attribute__((always_inline)) float wm_sin(float ph)
{
    float x = ph - (float)(int32_t)ph;
    if (x < 0.0f) x += 1.0f;
    float s = (x < 0.5f) ? (4.0f * x * (1.0f - 2.0f * x))
                         : (-4.0f * (x - 0.5f) * (1.0f - 2.0f * (x - 0.5f)));
    return s * (0.775f + 0.225f * (s < 0.0f ? -s : s));
}

static inline __attribute__((always_inline)) float wm_sat(float x)
{
    if (x > 1.35f) return 0.90f;
    if (x < -1.35f) return -0.90f;
    return x * (1.0f - 0.182f * x * x);
}

static inline __attribute__((always_inline)) float wm_clampf(float x, float lo, float hi)
{
    return (x < lo) ? lo : (x > hi) ? hi : x;
}

static inline __attribute__((always_inline)) float wm_read_chr(const float *buf, uint32_t wr, float dly)
{
    int32_t di = (int32_t)dly;
    float frac = dly - (float)di;
    uint32_t i0 = (wr - (uint32_t)di) & CHR_MASK;
    uint32_t i1 = (i0 - 1u) & CHR_MASK;
    return buf[i0] + (buf[i1] - buf[i0]) * frac;
}

/* 5-Stage Buchla 259 / Serge Smooth Sinusoidal Wavefolder with Symmetry Bias & DC Cancel */
static inline __attribute__((always_inline)) float wm_fold(float x, float fold_amt, float sym)
{
    if (fold_amt <= 0.002f && (sym > -0.005f && sym < 0.005f)) return x;
    {
        float drv = 1.0f + fold_amt * 4.4f; /* 1.0 -> 5.4x drive = 5 smooth West-Coast folds! */
        float bias = sym * 0.55f;
        float folded = wm_sin((x + bias) * drv * 0.25f) - wm_sin(bias * drv * 0.25f);
        /* Smooth crossfade from pure sine (fold=0) into folded harmonic spectrum */
        float blend = fold_amt * 3.5f;
        if (blend > 1.0f) blend = 1.0f;
        return x * (1.0f - blend) + folded * blend;
    }
}

/* ----------------------------------------------------- SRAM hot render loop --- */

static PLAT_RAM_CODE __attribute__((noinline)) void wm_dsp_loop(int32_t *lr, const wm_block_t *b)
{
    uint32_t i, v;
    uint32_t n = b->n;
    float gnow = gain_now;
    float gtgt = b->master_tgt;

    for (i = 0; i < n; i++) {
        float mix_l = 0.0f;
        float mix_r = 0.0f;

        /* ========== 1. 6-VOICE BUCHLA 259 WAVEFOLDER + 292 VACTROL LPG ========== */
        for (v = 0; v < WM_VOICES; v++) {
            wm_voice_t *vc = &voices[v];
            float amp, timb, vf, vs, vact;
            float ph_c, ph_m, ph_s, mod_sig, car_sig, folded, sig, lp, bp, hp, out;
            if (!vc->active) continue;

            /* 281 Function Generator A: Gate / Pluck Excitation */
            amp = vc->amp_env;
            if (vc->amp_st == ENV_ATK) {
                amp += (1.03f - amp) * b->amp_atk;
                if (amp >= 1.0f) { amp = 1.0f; vc->amp_st = ENV_DEC; }
            } else if (vc->amp_st == ENV_DEC) {
                if (b->strike_mode) {
                    /* Buchla 281 Transient Pluck: decays immediately to 0 (vactrol rings out!) */
                    amp -= amp * b->amp_dec;
                    if (amp < 0.001f) { amp = 0.0f; vc->amp_st = ENV_REL; }
                } else {
                    amp += (b->amp_sus - amp) * b->amp_dec;
                    if (amp <= b->amp_sus + 0.002f) { amp = b->amp_sus; vc->amp_st = ENV_SUS; }
                }
            } else if (vc->amp_st == ENV_SUS) {
                amp += (b->amp_sus - amp) * 0.003f;
            } else {
                amp -= amp * b->amp_rel;
                if (amp < 0.0002f) amp = 0.0f;
            }
            vc->amp_env = amp;

            /* 292 Dual-Stage CdS Vactrol Physics (fast LED snap + lingering phosphor tail!) */
            vf = vc->vact_fast;
            vs = vc->vact_slow;
            if (amp > vf) vf += (amp - vf) * b->vact_atk;
            else          vf -= vf * b->vact_dec_fast;

            if (vf > vs)  vs += (vf - vs) * (b->vact_atk * 0.45f);
            else          vs -= vs * b->vact_dec_slow;

            vc->vact_fast = vf;
            vc->vact_slow = vs;
            vact = vf * (1.0f - b->vact_ring_w) + vs * b->vact_ring_w;

            if (amp < 0.0002f && vact < 0.0003f && vc->amp_st == ENV_REL) {
                vc->active = 0u;
                vc->amp_st = ENV_IDLE;
                vc->vact_fast = 0.0f;
                vc->vact_slow = 0.0f;
                continue;
            }

            /* 281 Function Generator B: Timbre (Wavefold + FM) Envelope */
            timb = vc->timb_env;
            if (vc->timb_st == ENV_ATK) {
                timb += (1.03f - timb) * b->timb_atk;
                if (timb >= 1.0f) { timb = 1.0f; vc->timb_st = ENV_DEC; }
            } else if (vc->timb_st == ENV_DEC) {
                timb += (b->timb_sus - timb) * b->timb_dec;
            } else if (vc->timb_st == ENV_SUS) {
                timb += (b->timb_sus - timb) * 0.003f;
            } else {
                timb -= timb * b->vact_dec_fast;
                if (timb < 0.0002f) timb = 0.0f;
            }
            vc->timb_env = timb;

            /* Buchla 259 Modulation Oscillator (SINE / TRI / SAW / PULSE) */
            ph_m = vc->ph_mod + vc->inc_mod;
            if (ph_m >= 1.0f) ph_m -= (float)(int32_t)ph_m;
            vc->ph_mod = ph_m;

            if (b->mod_wave == WM_MOD_SINE) {
                mod_sig = wm_sin(ph_m);
            } else if (b->mod_wave == WM_MOD_TRI) {
                mod_sig = (ph_m < 0.5f) ? (4.0f * ph_m - 1.0f) : (3.0f - 4.0f * ph_m);
            } else if (b->mod_wave == WM_MOD_SAW) {
                mod_sig = 2.0f * ph_m - 1.0f;
            } else {
                mod_sig = (ph_m < 0.5f) ? 0.85f : -0.85f;
            }

            /* Buchla 259 Principal Carrier with Through-Zero Linear FM */
            ph_c = vc->ph_car + vc->inc_car;
            if (ph_c >= 1.0f) ph_c -= 1.0f;
            vc->ph_car = ph_c;

            ph_s = vc->ph_sub + vc->inc_sub;
            if (ph_s >= 1.0f) ph_s -= 1.0f;
            vc->ph_sub = ph_s;

            {
                float fm_amt = vc->fm_base * (0.35f + 0.65f * timb) * 0.85f;
                float fold_cur = vc->fold_base + timb * vc->fold_env_d;
                if (fold_cur > 1.0f) fold_cur = 1.0f;

                car_sig = wm_sin(ph_c + mod_sig * fm_amt);
                /* Balanced Ring Mod blend before folding */
                if (b->ring_mod > 0.005f) {
                    car_sig = car_sig * (1.0f - b->ring_mod * 0.65f)
                            + (car_sig * mod_sig) * (b->ring_mod * 1.15f);
                }

                /* 5-Stage Buchla 259 Wavefolder + Symmetry */
                folded = wm_fold(car_sig, fold_cur, b->sym);
                sig = folded + wm_sin(ph_s) * b->sub_lvl * 0.50f;
            }

            /* Buchla 292 Vactrol Low-Pass Gate (BOTH / LPF / VCA) */
            if (b->lpg_mode == WM_LPG_VCA) {
                /* Pure Vactrol VCA: full wavefolded harmonics ring organically! */
                out = sig * vact * vc->amp_scale;
            } else {
                /* 2x oversampled warm 12 dB/oct Vactrol SVF Low-Pass Filter */
                float cut = vc->lpg_offs_f + vact * 0.58f;
                if (cut > 0.74f) cut = 0.74f;
                lp = vc->svf_lp;
                bp = vc->svf_bp;
                hp = sig - lp - vc->lpg_q * bp;
                bp += cut * hp;
                lp += cut * bp;
                hp = sig - lp - vc->lpg_q * bp;
                bp += cut * hp;
                lp += cut * bp;
                vc->svf_lp = lp;
                vc->svf_bp = bp;

                if (b->lpg_mode == WM_LPG_BOTH) {
                    /* Iconic Buchla 292 BOTH mode: filter AND VCA coupled to vactrol! */
                    out = lp * vact * vc->amp_scale * 1.12f;
                } else {
                    /* LPF mode: vactrol sweeps filter cutoff, smooth envelope gates VCA */
                    out = lp * (0.20f * amp + 0.80f * vact) * vc->amp_scale;
                }
            }

            mix_l += out * vc->pan_l;
            mix_r += out * vc->pan_r;
        }

        /* ========== 2. STEREO CHORUS / DIMENSION / ENSEMBLE ========== */
        if (b->chr_on) {
            uint32_t wr = fx.chr_wr;
            float dry_l = mix_l, dry_r = mix_r;
            float pa = fx.chr_ph_a + b->chr_inc_a;
            float pb = fx.chr_ph_b + b->chr_inc_b;
            float la, lb, lc, dl1, dl2, dr1, dr2, wl, wrs, xl, xr;
            if (pa >= 1.0f) pa -= 1.0f;
            if (pb >= 1.0f) pb -= 1.0f;
            fx.chr_ph_a = pa;
            fx.chr_ph_b = pb;

            chr_l[wr] = dry_l;
            chr_r[wr] = dry_r;

            la = wm_sin(pa);
            lb = wm_sin(pa + 0.333333f);
            lc = wm_sin(pb);

            dl1 = b->chr_base_l + la * b->chr_dep_a + lc * b->chr_dep_b;
            dr1 = b->chr_base_r - la * b->chr_dep_a + wm_sin(pb + 0.25f) * b->chr_dep_b;
            dl2 = b->chr_base_l * 1.32f + lb * b->chr_dep_a * 0.85f;
            dr2 = b->chr_base_r * 1.32f + wm_sin(pa + 0.666667f) * b->chr_dep_a * 0.85f;

            wl  = 0.56f * wm_read_chr(chr_l, wr, dl1) + 0.44f * wm_read_chr(chr_r, wr, dl2);
            wrs = 0.56f * wm_read_chr(chr_r, wr, dr1) + 0.44f * wm_read_chr(chr_l, wr, dr2);

            fx.chr_lp_l += (wl  - fx.chr_lp_l) * 0.55f;
            fx.chr_lp_r += (wrs - fx.chr_lp_r) * 0.55f;

            xl = fx.chr_lp_l + (fx.chr_lp_l - fx.chr_lp_r) * b->chr_cross;
            xr = fx.chr_lp_r + (fx.chr_lp_r - fx.chr_lp_l) * b->chr_cross;
            mix_l = dry_l * (1.0f - b->chr_wet * 0.35f) + xl * b->chr_wet;
            mix_r = dry_r * (1.0f - b->chr_wet * 0.35f) + xr * b->chr_wet;
            fx.chr_wr = (wr + 1u) & CHR_MASK;
        }

        /* ========== 3. ANALOG STEREO BBD PING-PONG DELAY (ZERO RUNAWAY) ========== */
        if (b->dly_mix > 0.002f) {
            uint32_t wr = fx.dly_wr;
            int32_t dt_l, dt_r;
            float tap_l, tap_r, fb_l, fb_r;
            fx.dly_time_sm += (b->dly_tgt - fx.dly_time_sm) * 0.0009f;
            dt_l = (int32_t)fx.dly_time_sm;
            dt_r = (int32_t)(fx.dly_time_sm * 0.75f);
            if (dt_l < 64) dt_l = 64;
            if (dt_l > (int32_t)(DLY_LEN - 8u)) dt_l = (int32_t)(DLY_LEN - 8u);
            if (dt_r < 64) dt_r = 64;

            tap_l = (float)dly_l[(wr - (uint32_t)dt_l) & DLY_MASK] * (1.0f / 28000.0f);
            tap_r = (float)dly_r[(wr - (uint32_t)dt_r) & DLY_MASK] * (1.0f / 28000.0f);

            fx.dly_lp_l += (tap_l - fx.dly_lp_l) * 0.38f;
            fx.dly_lp_r += (tap_r - fx.dly_lp_r) * 0.38f;

            fb_l = wm_sat(mix_l + fx.dly_lp_r * b->dly_fb);
            fb_r = wm_sat(mix_r + fx.dly_lp_l * b->dly_fb);

            dly_l[wr] = (int16_t)wm_clampf(fb_l * 28000.0f, -32000.0f, 32000.0f);
            dly_r[wr] = (int16_t)wm_clampf(fb_r * 28000.0f, -32000.0f, 32000.0f);
            fx.dly_wr = (wr + 1u) & DLY_MASK;

            mix_l += fx.dly_lp_l * b->dly_mix;
            mix_r += fx.dly_lp_r * b->dly_mix;
        }

        /* ========== 4. SPRING / ROOM / HALL REVERB (EXACT UNITY-GAIN ALLPASSES!) ========== */
        if (b->rev_on && b->rev_mix > 0.002f) {
            float rin = (mix_l + mix_r) * 0.44f;
            float d = b->rev_diff;
            float d2 = d * 0.85f;
            float dec = b->rev_decay;
            float dmp = b->rev_damp;
            float x, t, apv, xl, xr, out_l, out_r;
            uint32_t t_rd, t_ld;

            /* 4-stage TRUE unity-gain Schroeder diffuser (|H(jw)| == 1.000) */
            x = wm_sat(rin);
            t = rv_ap1[fx.rv_i1]; apv = x + t * d;  rv_ap1[fx.rv_i1] = apv; x = t - apv * d;
            if (++fx.rv_i1 >= RV_AP1) fx.rv_i1 = 0u;
            t = rv_ap2[fx.rv_i2]; apv = x + t * d;  rv_ap2[fx.rv_i2] = apv; x = t - apv * d;
            if (++fx.rv_i2 >= RV_AP2) fx.rv_i2 = 0u;
            t = rv_ap3[fx.rv_i3]; apv = x + t * d2; rv_ap3[fx.rv_i3] = apv; x = t - apv * d2;
            if (++fx.rv_i3 >= RV_AP3) fx.rv_i3 = 0u;
            t = rv_ap4[fx.rv_i4]; apv = x + t * d2; rv_ap4[fx.rv_i4] = apv; x = t - apv * d2;
            if (++fx.rv_i4 >= RV_AP4) fx.rv_i4 = 0u;

            /* Left passive tank */
            xl = x + fx.rv_r_out * dec;
            t = rv_la1[fx.rv_la1]; apv = xl - t * 0.50f; rv_la1[fx.rv_la1] = apv; xl = t + apv * 0.50f;
            if (++fx.rv_la1 >= RV_LA1) fx.rv_la1 = 0u;
            rv_ld1[fx.rv_ld1] = xl;
            if (++fx.rv_ld1 >= RV_LD1) fx.rv_ld1 = 0u;
            xl = rv_ld1[fx.rv_ld1];
            fx.rv_lpf_l += (xl - fx.rv_lpf_l) * dmp;
            xl = fx.rv_lpf_l * dec;
            t = rv_la2[fx.rv_la2]; apv = xl + t * 0.42f; rv_la2[fx.rv_la2] = apv; xl = t - apv * 0.42f;
            if (++fx.rv_la2 >= RV_LA2) fx.rv_la2 = 0u;
            rv_ld2[fx.rv_ld2] = xl;
            if (++fx.rv_ld2 >= RV_LD2) fx.rv_ld2 = 0u;
            fx.rv_l_out = rv_ld2[fx.rv_ld2];

            /* Right passive tank */
            xr = x + fx.rv_l_out * dec;
            t = rv_ra1[fx.rv_ra1]; apv = xr - t * 0.50f; rv_ra1[fx.rv_ra1] = apv; xr = t + apv * 0.50f;
            if (++fx.rv_ra1 >= RV_RA1) fx.rv_ra1 = 0u;
            rv_rd1[fx.rv_rd1] = xr;
            if (++fx.rv_rd1 >= RV_RD1) fx.rv_rd1 = 0u;
            xr = rv_rd1[fx.rv_rd1];
            fx.rv_lpf_r += (xr - fx.rv_lpf_r) * dmp;
            xr = fx.rv_lpf_r * dec;
            t = rv_ra2[fx.rv_ra2]; apv = xr + t * 0.42f; rv_ra2[fx.rv_ra2] = apv; xr = t - apv * 0.42f;
            if (++fx.rv_ra2 >= RV_RA2) fx.rv_ra2 = 0u;
            rv_rd2[fx.rv_rd2] = xr;
            if (++fx.rv_rd2 >= RV_RD2) fx.rv_rd2 = 0u;
            fx.rv_r_out = rv_rd2[fx.rv_rd2];

            t_rd = fx.rv_rd1 + 421u; if (t_rd >= RV_RD1) t_rd -= RV_RD1;
            t_ld = fx.rv_ld1 + 503u; if (t_ld >= RV_LD1) t_ld -= RV_LD1;
            out_l = 0.62f * fx.rv_l_out + 0.38f * rv_rd1[t_rd];
            out_r = 0.62f * fx.rv_r_out + 0.38f * rv_ld1[t_ld];

            mix_l += out_l * b->rev_mix;
            mix_r += out_r * b->rev_mix;
        }

        /* ========== 5. STEREO DC BLOCKER + MASTER GAIN + SOFT LIMITER ========== */
        {
            float yl = mix_l - fx.dc_xl + 0.9965f * fx.dc_yl;
            float yr = mix_r - fx.dc_xr + 0.9965f * fx.dc_yr;
            fx.dc_xl = mix_l; fx.dc_yl = yl;
            fx.dc_xr = mix_r; fx.dc_yr = yr;

            yl = wm_sat(yl * 0.85f);
            yr = wm_sat(yr * 0.85f);

            gnow += (gtgt - gnow) * 0.010f;
            lr[2u * i]      = (int32_t)(yl * gnow);
            lr[2u * i + 1u] = (int32_t)(yr * gnow);
        }
    }

    gain_now = gnow;
}

/* ------------------------------------------- block-rate helpers (XIP) --- */

static float wm_env_c(uint8_t val)
{
    float x = (float)val * 0.01f;
    float ms = 2.0f + x * x * 2400.0f;
    return 1.0f - fm_exp2f(-1.442695f / (ms * (WM_SR * 0.001f)));
}

static float wm_note_hz(float note)
{
    return 440.0f * fm_exp2f((note - 69.0f) * (1.0f / 12.0f));
}

static float wm_vel_map(uint8_t vel)
{
    float v = (float)vel * (1.0f / 127.0f);
    if (g_vel_curve == 0u) return fm_sqrtf(v);
    if (g_vel_curve == 2u) return v * v;
    return v;
}

/* Evaluate live Buchla 259 folded waveform for UI oscilloscope */
float wm_eval_scope(const wm_preset_t *p, const wm_meter_t *m, float ph)
{
    float ratio = WM_RATIOS[p->fm_ratio & 15u];
    float fm_amt = ((m && m->active_count > 0u) ? m->live_fm : ((float)p->fm_idx * 0.01f)) * 0.65f;
    float fold_amt = (m && m->active_count > 0u) ? m->live_fold : ((float)p->fold * 0.01f);
    float sym = (float)p->sym * 0.011f;
    float mph = ph * ratio;
    float ms, cs;

    mph -= (float)(int32_t)mph;
    if (p->mod_wave == WM_MOD_SINE)      ms = fm_sin_turns(mph);
    else if (p->mod_wave == WM_MOD_TRI)  ms = (mph < 0.5f) ? (4.0f * mph - 1.0f) : (3.0f - 4.0f * mph);
    else if (p->mod_wave == WM_MOD_SAW)  ms = 2.0f * mph - 1.0f;
    else                                 ms = (mph < 0.5f) ? 0.85f : -0.85f;

    cs = fm_sin_turns(ph + ms * fm_amt);
    if (p->ring_mod > 0u) {
        float rm = (float)p->ring_mod * 0.01f;
        cs = cs * (1.0f - rm * 0.65f) + (cs * ms) * (rm * 1.15f);
    }
    return wm_fold(cs, fold_amt, sym);
}

static void wm_clear_fx(void)
{
    uint32_t i;
    for (i = 0; i < CHR_LEN; i++) { chr_l[i] = 0.0f; chr_r[i] = 0.0f; }
    for (i = 0; i < DLY_LEN; i++) { dly_l[i] = 0;    dly_r[i] = 0; }
    for (i = 0; i < RV_AP1; i++) rv_ap1[i] = 0.0f;
    for (i = 0; i < RV_AP2; i++) rv_ap2[i] = 0.0f;
    for (i = 0; i < RV_AP3; i++) rv_ap3[i] = 0.0f;
    for (i = 0; i < RV_AP4; i++) rv_ap4[i] = 0.0f;
    for (i = 0; i < RV_LA1; i++) rv_la1[i] = 0.0f;
    for (i = 0; i < RV_LD1; i++) rv_ld1[i] = 0.0f;
    for (i = 0; i < RV_LA2; i++) rv_la2[i] = 0.0f;
    for (i = 0; i < RV_LD2; i++) rv_ld2[i] = 0.0f;
    for (i = 0; i < RV_RA1; i++) rv_ra1[i] = 0.0f;
    for (i = 0; i < RV_RD1; i++) rv_rd1[i] = 0.0f;
    for (i = 0; i < RV_RA2; i++) rv_ra2[i] = 0.0f;
    for (i = 0; i < RV_RD2; i++) rv_rd2[i] = 0.0f;
}

static void wm_clear_voices(void)
{
    uint32_t v;
    for (v = 0; v < WM_VOICES; v++) {
        voices[v] = (wm_voice_t){0};
        voices[v].note = -1;
    }
}

void wm_dsp_init(void)
{
    wm_clear_voices();
    fx = (wm_fx_t){0};
    fx.dly_time_sm = 7200.0f;
    wm_clear_fx();
    meter = (wm_meter_t){0};
    voice_clock = 0u;
    lfo_ph = 0.0f;
    uncert_cur = 0.0f;
    uncert_tgt = 0.0f;
    bend_semi = 0.0f;
    mod_wheel = 0.0f;
    chan_prs = 0.0f;
    sustain_down = 0u;
    gain_now = 0.0f;
    demo_on = 0u;
    demo_step = 0u;
    demo_samples = 0u;
    demo_held[0] = demo_held[1] = demo_held[2] = 0u;
}

void wm_dsp_set_preset(const wm_preset_t *p)
{
    if (p) cur_p = *p;
}

void wm_dsp_set_global(uint8_t bend_range, uint8_t vel_curve, uint8_t prs_dest)
{
    g_bend_range = bend_range < 1u ? 1u : (bend_range > 12u ? 12u : bend_range);
    g_vel_curve  = vel_curve > 2u ? 1u : vel_curve;
    g_prs_dest   = prs_dest > 3u ? 1u : prs_dest;
}

static int32_t alloc_voice(int32_t note)
{
    uint32_t v;
    int32_t best = -1;
    uint32_t oldest = 0xFFFFFFFFu;

    for (v = 0; v < WM_VOICES; v++) {
        if (voices[v].active && voices[v].note == note) return (int32_t)v;
    }
    for (v = 0; v < WM_VOICES; v++) {
        if (!voices[v].active) return (int32_t)v;
    }
    for (v = 0; v < WM_VOICES; v++) {
        if (!voices[v].gate && voices[v].age < oldest) {
            oldest = voices[v].age;
            best = (int32_t)v;
        }
    }
    if (best >= 0) return best;
    oldest = 0xFFFFFFFFu;
    for (v = 0; v < WM_VOICES; v++) {
        if (voices[v].age < oldest) { oldest = voices[v].age; best = (int32_t)v; }
    }
    return best < 0 ? 0 : best;
}

static void trigger_voice(uint32_t idx, int32_t note, uint8_t vel, float det_semi, float pan)
{
    wm_voice_t *vc = &voices[idx];
    float vf = wm_vel_map(vel);
    float vs = (float)cur_p.vel_sens * 0.01f;
    float dyn = (1.0f - vs) + vs * vf;
    int legato = (cur_p.voice_mode == 2u && vc->active && vc->gate && cur_p.glide > 0u);

    vc->note = note;
    vc->age = ++voice_clock;
    vc->active = 1u;
    vc->gate = 1u;
    vc->held = 0u;
    vc->vel = vel;
    vc->prs = 0u;
    vc->vel_f = vf;
    vc->pitch_tgt = (float)note + det_semi;
    if (!legato || vc->pitch_cur < 1.0f) {
        vc->pitch_cur = vc->pitch_tgt;
        vc->ph_car = 0.0f;
        vc->ph_mod = 0.0f;
        vc->ph_sub = 0.0f;
        vc->amp_st = ENV_ATK;
        vc->timb_st = ENV_ATK;
    }

    vc->amp_scale = (0.20f + 0.24f * dyn) * ((cur_p.voice_mode == 1u) ? 0.62f : 1.0f);

    {
        float sp = (float)cur_p.spread * 0.01f;
        float p = 0.5f + pan * 0.42f * sp;
        vc->pan_l = fm_sqrtf(wm_clampf(1.0f - p, 0.05f, 0.95f));
        vc->pan_r = fm_sqrtf(wm_clampf(p, 0.05f, 0.95f));
    }
}

void wm_dsp_note_on(int32_t note, uint8_t vel)
{
    if (vel == 0u) { wm_dsp_note_off(note); return; }
    if (note < 12) note = 12;
    if (note > 115) note = 115;

    if (cur_p.voice_mode == 2u) {
        trigger_voice(0u, note, vel, 0.0f, 0.0f);
    } else if (cur_p.voice_mode == 1u) {
        trigger_voice(0u, note, vel,  0.00f,  0.00f);
        trigger_voice(1u, note, vel, -0.09f, -0.82f);
        trigger_voice(2u, note, vel,  0.09f,  0.82f);
    } else {
        static const float PAN6[6] = { -0.76f, 0.76f, -0.34f, 0.34f, -0.58f, 0.58f };
        int32_t idx = alloc_voice(note);
        trigger_voice((uint32_t)idx, note, vel, 0.0f, PAN6[idx % 6]);
    }
}

void wm_dsp_note_off(int32_t note)
{
    uint32_t v;
    for (v = 0; v < WM_VOICES; v++) {
        if (voices[v].active && voices[v].note == note && voices[v].gate) {
            if (sustain_down) {
                voices[v].held = 1u;
            } else {
                voices[v].gate = 0u;
                voices[v].amp_st = ENV_REL;
                voices[v].timb_st = ENV_REL;
            }
        }
    }
}

void wm_dsp_poly_pressure(int32_t note, uint8_t prs)
{
    uint32_t v;
    for (v = 0; v < WM_VOICES; v++) {
        if (voices[v].active && voices[v].note == note) voices[v].prs = prs;
    }
}

void wm_dsp_channel_pressure(uint8_t prs) { chan_prs = (float)prs * (1.0f / 127.0f); }
void wm_dsp_pitch_bend(int32_t bend14)    { bend_semi = ((float)bend14 * (1.0f / 8192.0f)) * (float)g_bend_range; }
void wm_dsp_mod_wheel(uint8_t val)        { mod_wheel = (float)val * (1.0f / 127.0f); }

void wm_dsp_sustain(uint8_t down)
{
    uint32_t v;
    sustain_down = down ? 1u : 0u;
    if (!sustain_down) {
        for (v = 0; v < WM_VOICES; v++) {
            if (voices[v].active && voices[v].held) {
                voices[v].held = 0u;
                voices[v].gate = 0u;
                voices[v].amp_st = ENV_REL;
                voices[v].timb_st = ENV_REL;
            }
        }
    }
}

void wm_dsp_all_notes_off(void)
{
    uint32_t v;
    sustain_down = 0u;
    for (v = 0; v < WM_VOICES; v++) {
        if (voices[v].active) {
            voices[v].gate = 0u;
            voices[v].held = 0u;
            voices[v].amp_st = ENV_REL;
            voices[v].timb_st = ENV_REL;
        }
    }
}

void wm_dsp_panic(void)
{
    demo_on = 0u;
    wm_clear_voices();
    wm_clear_fx();
}

static void demo_release_held(void)
{
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        if (demo_held[i]) {
            wm_dsp_note_off((int32_t)demo_held[i]);
            demo_held[i] = 0u;
        }
    }
}

void wm_dsp_demo_toggle(int on)
{
    if (on && !demo_on) {
        demo_on = 1u;
        demo_step = 0u;
        demo_samples = 1u;
    } else if (!on && demo_on) {
        demo_on = 0u;
        demo_release_held();
    }
}

int wm_dsp_demo_running(void) { return demo_on ? 1 : 0; }
void wm_dsp_get_meter(wm_meter_t *m) { if (m) *m = meter; }

/* ------------------------------------------- block setup & render entry --- */

void wm_dsp_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    wm_block_t blk;
    uint32_t v, active_cnt = 0u;
    float lfo_hz, lfo_val, ratio, glide_c, base_offs, uncert_mod;
    float max_vact = 0.0f, disp_fold = (float)cur_p.fold * 0.01f, disp_fm = (float)cur_p.fm_idx * 0.01f;

    /* Advance built-in West-Coast demo */
    if (demo_on) {
        if (demo_samples <= n) {
            uint32_t i;
            const demo_step_t *st = &DEMO_SEQ[demo_step];
            demo_release_held();
            for (i = 0; i < 3u; i++) {
                if (st->n[i]) {
                    wm_dsp_note_on((int32_t)st->n[i], st->vel);
                    demo_held[i] = st->n[i];
                }
            }
            demo_step = (demo_step + 1u) % 12u;
            demo_samples = (uint32_t)st->len * 9200u;
        } else {
            demo_samples -= n;
        }
    }

    /* 281 LFO + 266 Source of Uncertainty fluctuating random voltage */
    lfo_hz = 0.25f + (float)cur_p.lfo_rate * (float)cur_p.lfo_rate * 0.0009f;
    lfo_ph += lfo_hz * (float)n * WM_INV_SR;
    if (lfo_ph >= 1.0f) {
        lfo_ph -= (float)(int32_t)lfo_ph;
        uncert_rng ^= uncert_rng << 13;
        uncert_rng ^= uncert_rng >> 17;
        uncert_rng ^= uncert_rng << 5;
        uncert_tgt = (float)(int32_t)(uncert_rng >> 9) * (1.0f / 4194304.0f);
    }
    lfo_val = fm_sin_turns(lfo_ph);
    uncert_cur += (uncert_tgt - uncert_cur) * 0.08f;
    uncert_mod = uncert_cur * ((float)cur_p.uncert * 0.01f);

    /* Configure block parameters */
    blk = (wm_block_t){0};
    blk.n           = n;
    blk.mod_wave    = cur_p.mod_wave & 3u;
    blk.lpg_mode    = cur_p.lpg_mode > 2u ? 0u : cur_p.lpg_mode;
    blk.strike_mode = cur_p.strike_mode ? 1u : 0u;
    blk.sym         = (float)cur_p.sym * 0.011f;
    blk.ring_mod    = (float)cur_p.ring_mod * 0.01f;
    blk.sub_lvl     = (float)cur_p.sub_lvl * 0.01f;

    /* 292 Vactrol attack & dual-stage decay */
    blk.vact_atk      = wm_env_c(cur_p.strike_mode ? 2u : (cur_p.amp_atk > 12u ? 12u : cur_p.amp_atk));
    blk.vact_dec_fast = wm_env_c(cur_p.lpg_dec);
    blk.vact_dec_slow = wm_env_c((uint8_t)wm_clampf((float)cur_p.lpg_dec + 22.0f + (float)cur_p.vact_ring * 0.28f, 10.0f, 96.0f));
    blk.vact_ring_w   = (float)cur_p.vact_ring * 0.0055f; /* up to 0.55 slow phosphor ring */

    blk.amp_atk  = wm_env_c(cur_p.amp_atk);
    blk.amp_dec  = wm_env_c(cur_p.amp_dec);
    blk.amp_sus  = (float)cur_p.amp_sus * 0.01f;
    blk.amp_rel  = wm_env_c(cur_p.amp_rel);
    blk.timb_atk = wm_env_c(cur_p.timb_atk);
    blk.timb_dec = wm_env_c(cur_p.timb_dec);
    blk.timb_sus = (float)cur_p.timb_sus * 0.01f;

    /* 4-Mode Stereo Chorus */
    blk.chr_on = (cur_p.chr_mode != WM_CHR_OFF) ? 1u : 0u;
    if (cur_p.chr_mode == WM_CHR_STUDIO) {
        blk.chr_inc_a = 0.40f * WM_INV_SR; blk.chr_inc_b = 0.72f * WM_INV_SR;
        blk.chr_base_l = 340.0f; blk.chr_base_r = 370.0f;
        blk.chr_dep_a = 70.0f; blk.chr_dep_b = 14.0f; blk.chr_wet = 0.36f; blk.chr_cross = 0.12f;
    } else if (cur_p.chr_mode == WM_CHR_DIMEN) {
        blk.chr_inc_a = 0.28f * WM_INV_SR; blk.chr_inc_b = 0.52f * WM_INV_SR;
        blk.chr_base_l = 220.0f; blk.chr_base_r = 290.0f;
        blk.chr_dep_a = 34.0f; blk.chr_dep_b = 10.0f; blk.chr_wet = 0.44f; blk.chr_cross = 0.34f;
    } else if (cur_p.chr_mode == WM_CHR_ENSEM) {
        blk.chr_inc_a = 0.54f * WM_INV_SR; blk.chr_inc_b = 5.40f * WM_INV_SR;
        blk.chr_base_l = 410.0f; blk.chr_base_r = 450.0f;
        blk.chr_dep_a = 105.0f; blk.chr_dep_b = 20.0f; blk.chr_wet = 0.48f; blk.chr_cross = 0.22f;
    }

    /* Feedback-free Analog BBD Delay */
    blk.dly_tgt = 2400.0f + (float)cur_p.dly_time * 134.0f;
    blk.dly_fb  = 0.18f + (float)cur_p.dly_mix * 0.0018f;
    blk.dly_mix = (float)cur_p.dly_mix * 0.0056f;

    /* 4-Mode Exact Unity-Gain Reverb (OFF / SPRING / ROOM / HALL) */
    blk.rev_on = (cur_p.rev_mode != WM_REV_OFF && cur_p.rev_mix > 0u) ? 1u : 0u;
    {
        float rmix = (float)cur_p.rev_mix * 0.01f;
        float rsz  = (float)cur_p.rev_size * 0.01f;
        if (cur_p.rev_mode == WM_REV_SPRING) {
            /* Classic Buchla 205/200 bright spring tank dispersion */
            blk.rev_decay = 0.36f + rsz * 0.30f;
            blk.rev_damp  = 0.70f;
            blk.rev_diff  = 0.72f;
            blk.rev_mix   = rmix * 0.70f;
        } else if (cur_p.rev_mode == WM_REV_ROOM) {
            blk.rev_decay = 0.28f + rsz * 0.26f;
            blk.rev_damp  = 0.45f;
            blk.rev_diff  = 0.56f;
            blk.rev_mix   = rmix * 0.66f;
        } else {
            /* Lush passive concert hall */
            blk.rev_decay = 0.44f + rsz * 0.30f;
            blk.rev_damp  = 0.46f;
            blk.rev_diff  = 0.66f;
            blk.rev_mix   = rmix * 0.74f;
        }
    }

    blk.master_tgt = (float)master_q12 * (1.0f / 4096.0f) * 8600000.0f;

    ratio = WM_RATIOS[cur_p.fm_ratio & 15u];
    glide_c = (cur_p.glide == 0u) ? 1.0f
            : (1.0f - fm_exp2f(-1.442695f * (float)n / (800.0f + (float)cur_p.glide * (float)cur_p.glide * 3.8f)));
    base_offs = 0.025f + (float)cur_p.lpg_offs * (float)cur_p.lpg_offs * 0.000038f;

    for (v = 0; v < WM_VOICES; v++) {
        wm_voice_t *vc = &voices[v];
        meter.voice_lvl[v] = 0u;
        if (!vc->active) continue;
        active_cnt++;

        {
            float p_prs = (float)vc->prs * (1.0f / 127.0f);
            float prs = (p_prs > chan_prs) ? p_prs : chan_prs;
            float v_dep = (float)cur_p.vib_depth * 0.0045f + mod_wheel * 0.30f;
            float f_lfo = lfo_val * ((float)cur_p.fold_lfo * 0.0038f) + uncert_mod * 0.22f;
            float f_prs = (g_prs_dest == 1u || g_prs_dest == 3u) ? prs * 0.45f : 0.0f;
            float l_prs = (g_prs_dest == 2u || g_prs_dest == 3u) ? prs * 0.24f : 0.0f;
            float hz, vact_live;

            vc->pitch_cur += (vc->pitch_tgt - vc->pitch_cur) * glide_c;
            hz = wm_note_hz(vc->pitch_cur + bend_semi + lfo_val * v_dep + uncert_mod * 0.08f);
            if (hz < 20.0f) hz = 20.0f;
            if (hz > 13500.0f) hz = 13500.0f;

            vc->inc_car = hz * WM_INV_SR;
            vc->inc_mod = wm_clampf(hz * ratio, 16.0f, 16500.0f) * WM_INV_SR;
            vc->inc_sub = hz * 0.5f * WM_INV_SR;

            vc->fold_base  = wm_clampf((float)cur_p.fold * 0.01f + f_lfo + f_prs + mod_wheel * 0.28f, 0.0f, 1.0f);
            vc->fold_env_d = (float)cur_p.fold_env * 0.01f * (0.45f + 0.55f * vc->vel_f);
            vc->fm_base    = wm_clampf((float)cur_p.fm_idx * 0.01f + uncert_mod * 0.16f, 0.0f, 1.0f);
            vc->lpg_offs_f = wm_clampf(base_offs + l_prs + (vc->pitch_cur - 60.0f) * 0.0018f, 0.02f, 0.55f);
            vc->lpg_q      = 1.42f - (float)cur_p.lpg_reso * 0.0108f;

            vact_live = vc->vact_fast * (1.0f - blk.vact_ring_w) + vc->vact_slow * blk.vact_ring_w;
            meter.voice_lvl[v] = (uint8_t)wm_clampf(vact_live * 255.0f, 0.0f, 255.0f);
            if (vact_live >= max_vact) {
                max_vact = vact_live;
                disp_fold = wm_clampf(vc->fold_base + vc->timb_env * vc->fold_env_d, 0.0f, 1.0f);
                disp_fm   = vc->fm_base * (0.35f + 0.65f * vc->timb_env);
            }
        }
    }

    PLAT_FAR(wm_dsp_loop)(lr, &blk);

    meter.active_count = (uint8_t)active_cnt;
    meter.live_fold = disp_fold;
    meter.live_fm   = disp_fm;
    meter.live_vact = wm_clampf(max_vact, 0.0f, 1.0f);
}
