/* SPDX-License-Identifier: MPL-2.0 */
/* WestMaestro DSP interface:
 *   - 6-voice West-Coast Buchla 259 / 292 Complex Oscillator + Wavefolder + Vactrol LPG
 *   - Principal Sine-Core Oscillator + 5-Stage Wavefolder + Symmetry Bias + Sub Octave
 *   - Modulation Oscillator (16 harmonic & West-Coast inharmonic ratios, 4 waveforms)
 *     with Through-Zero Linear FM & Ring Modulation
 *   - Buchla 292 Vactrol Low-Pass Gate (BOTH / LPF / VCA) with dual-stage nonlinear CdS ring
 *   - Buchla 281 Dual Function Generator (Pluck Strike or Sustained ASR + Timbre Envelope)
 *   - Buchla 266 Source of Uncertainty (organic smooth fluctuating random modulation)
 *   - Feedback-free Stereo Chorus (4 modes), Analog BBD Delay, and Spring/Room/Hall Reverb
 *   - 48 Musical West-Coast Factory Presets (P00..P47) + 64 Saveable User Slots (U00..U63) */
#pragma once
#include <stdint.h>

#define WM_VOICES    6u
#define WM_NRATIOS   16u        /* 16 harmonic & West-Coast metallic/woody ratios */
#define WM_NMODW     4u         /* SINE, TRI, SAW, PULSE */
#define WM_NLPG      3u         /* BOTH (Combo LPG), LPF, VCA */
#define WM_NCHR      4u         /* OFF, CHORUS, DIMEN, ENSEM */
#define WM_NREV      4u         /* OFF, SPRING, ROOM, HALL */
#define WM_NFACTORY  48u        /* P00..P47 West-Coast factory presets */
#define WM_NUSER     64u        /* U00..U63 saveable user slots */

/* Modulator oscillator waveforms */
enum {
    WM_MOD_SINE = 0,
    WM_MOD_TRI,
    WM_MOD_SAW,
    WM_MOD_PULSE
};

/* Buchla 292 Low-Pass Gate modes */
enum {
    WM_LPG_BOTH = 0,            /* Classic Combo LPG: vactrol sweeps cutoff & VCA together */
    WM_LPG_LPF,                 /* Warm vactrol Low-Pass Filter */
    WM_LPG_VCA                  /* Pure vactrol Amplitude Gate (full folded harmonics) */
};

/* Chorus modes */
enum {
    WM_CHR_OFF = 0,
    WM_CHR_STUDIO,
    WM_CHR_DIMEN,
    WM_CHR_ENSEM
};

/* Reverb modes */
enum {
    WM_REV_OFF = 0,
    WM_REV_SPRING,              /* Classic Buchla 205 / 200 spring tank */
    WM_REV_ROOM,                /* Warm acoustic wood room */
    WM_REV_HALL                 /* Lush spacious hall */
};

/* Preset categories */
enum {
    WM_CAT_PLUCK = 0,           /* LPG Plucks, Bongos, Marimbas & Bells */
    WM_CAT_PAD,                 /* Evolving West-Coast Pads & Swells */
    WM_CAT_KEYS,                /* Complex Keys, Folding EPs & Chimes */
    WM_CAT_LEAD                 /* Basses, Liquid Leads & Mono */
};

/* Preset record: 48 bytes exact -> 32 * 48 + 16 = 1552 B <= PLAT_STORE_MAX (3840 B) */
typedef struct {
    char    name[12];           /* 11 ASCII chars + NUL */
    uint8_t cat;                /* WM_CAT_* (0..3) */
    /* Buchla 259 Complex Oscillator & 5-Stage Wavefolder */
    uint8_t fold;               /* 0..100 wavefolder drive (0=pure sine, 100=5-stage fold) */
    int8_t  sym;                /* -50..+50 wavefolder symmetry bias (even harmonics!) */
    uint8_t fold_env;           /* 0..100 281 Timbre Envelope -> wavefold + FM depth */
    uint8_t fm_idx;             /* 0..100 Through-Zero linear FM index */
    uint8_t fm_ratio;           /* 0..15 modulator ratio table index */
    uint8_t mod_wave;           /* WM_MOD_* (0..3) */
    uint8_t ring_mod;           /* 0..100 balanced ring modulation blend */
    uint8_t sub_lvl;            /* 0..100 -1 octave pure sine sub weight */
    /* Buchla 292 Vactrol Low-Pass Gate */
    uint8_t lpg_mode;           /* WM_LPG_* (0=BOTH, 1=LPF, 2=VCA) */
    uint8_t lpg_dec;            /* 0..100 vactrol natural decay time */
    uint8_t vact_ring;          /* 0..100 dual-stage CdS vactrol lingering tail glow */
    uint8_t lpg_reso;           /* 0..100 gentle resonant ping on LPG filter */
    uint8_t lpg_offs;           /* 0..100 base filter brightness / openness */
    uint8_t strike_mode;        /* 0=GATE (ASR sustain), 1=PLUCK (281 transient strike!) */
    /* Buchla 281 Dual Function Generators (Amp & Timbre) */
    uint8_t amp_atk;            /* 0..100 */
    uint8_t amp_dec;            /* 0..100 */
    uint8_t amp_sus;            /* 0..100 */
    uint8_t amp_rel;            /* 0..100 */
    uint8_t timb_atk;           /* 0..100 */
    uint8_t timb_dec;           /* 0..100 */
    uint8_t timb_sus;           /* 0..100 */
    /* Buchla 266 Source of Uncertainty & LFO */
    uint8_t uncert;             /* 0..100 smooth organic fluctuating random modulation */
    uint8_t lfo_rate;           /* 0..100 */
    uint8_t fold_lfo;           /* 0..100 LFO -> wavefolder motion */
    uint8_t vib_depth;          /* 0..100 */
    /* Playability */
    uint8_t vel_sens;           /* 0..100 velocity -> strike energy & wavefold */
    uint8_t voice_mode;         /* 0=POLY6, 1=UNI3, 2=MONO */
    uint8_t glide;              /* 0..100 */
    uint8_t spread;             /* 0..100 stereo pan width */
    /* West-Coast Studio FX (100% feedback-free!) */
    uint8_t chr_mode;           /* WM_CHR_* (0..3) */
    uint8_t dly_mix;            /* 0..100 analog BBD stereo delay mix */
    uint8_t dly_time;           /* 0..100 BBD delay time (55..358 ms) */
    uint8_t rev_mode;           /* WM_REV_* (0..3: OFF, SPRING, ROOM, HALL) */
    uint8_t rev_mix;            /* 0..100 */
    uint8_t rev_size;           /* 0..100 */
    uint8_t rsv[4];
} wm_preset_t;

_Static_assert(sizeof(wm_preset_t) == 52u, "wm_preset_t size check");

/* Live telemetry for the Buchla 259 Wavefolder Scope & 292 Vactrol Glow */
typedef struct {
    uint8_t active_count;       /* 0..6 sounding voices */
    uint8_t voice_lvl[WM_VOICES];
    float   live_fold;          /* 0..1 live modulated wavefolder drive */
    float   live_fm;            /* 0..1 live modulated FM index */
    float   live_vact;          /* 0..1 live CdS vactrol lamp brightness */
} wm_meter_t;

/* Evaluate one point of the live Buchla 259 folded waveform (ph in [0, 1)) for UI oscilloscope */
float wm_eval_scope(const wm_preset_t *p, const wm_meter_t *m, float ph);

void wm_dsp_init(void);
void wm_dsp_set_preset(const wm_preset_t *p);
void wm_dsp_set_global(uint8_t bend_range, uint8_t vel_curve, uint8_t prs_dest);
void wm_dsp_note_on(int32_t note, uint8_t vel);
void wm_dsp_note_off(int32_t note);
void wm_dsp_poly_pressure(int32_t note, uint8_t prs);
void wm_dsp_channel_pressure(uint8_t prs);
void wm_dsp_pitch_bend(int32_t bend14);
void wm_dsp_mod_wheel(uint8_t val);
void wm_dsp_sustain(uint8_t down);
void wm_dsp_all_notes_off(void);
void wm_dsp_panic(void);
void wm_dsp_demo_toggle(int on);
int  wm_dsp_demo_running(void);
void wm_dsp_render(int32_t *lr, uint32_t n, uint32_t master_q12);
void wm_dsp_get_meter(wm_meter_t *m);
