/* SPDX-License-Identifier: MPL-2.0 */
/* WestMaestro 48 Musical West-Coast Factory Presets (P00 .. P47):
 *   P00-P11 : Buchla 292 Vactrol LPG Plucks, Bongos, Marimbas & Bells
 *   P12-P23 : Evolving West-Coast Wavefolder Pads & Swells
 *   P24-P35 : Complex Oscillator Keys, Folding EPs & Metallic Chimes
 *   P36-P47 : Rubber Basses, Liquid Leads, Mono & Init 259 */
#pragma once
#include "wm_dsp.h"

#define WMP(nm, cat, fld, sym, fenv, fmi, fmr, mw, rm, sub, \
            lpgm, lpgd, vr, lpgr, lpgo, strk, \
            aa, ad, as, ar, ta, td, ts, \
            unc, lr, flfo, vd, \
            vel, vm, gl, sp, \
            cm, dm, dt, rvm, rvx, rvs) \
    { nm, cat, fld, sym, fenv, fmi, fmr, mw, rm, sub, \
      lpgm, lpgd, vr, lpgr, lpgo, strk, \
      aa, ad, as, ar, ta, td, ts, \
      unc, lr, flfo, vd, \
      vel, vm, gl, sp, \
      cm, dm, dt, rvm, rvx, rvs, {0,0,0,0} }

static const wm_preset_t WM_FACTORY[WM_NFACTORY] = {
    /* ============ P00 - P11: LPG PLUCKS, BONGOS, MARIMBAS & BELLS ============ */
    WMP("BUCHLA BONG", WM_CAT_PLUCK, 44,  10, 56, 26,  3, 0,  0, 14,
        WM_LPG_BOTH, 28, 62, 26, 14, 1,  0, 22,  0, 26,  0, 20,  0,
        14, 34,  8,  0,  86, 0,  0, 62,  WM_CHR_OFF,    14, 48, WM_REV_SPRING, 26, 46),

    WMP("VACTROL MAR", WM_CAT_PLUCK, 28,   0, 42, 34,  9, 0,  0, 10,
        WM_LPG_BOTH, 34, 70, 14, 18, 1,  0, 26,  0, 30,  0, 18,  0,
         8, 28,  0,  0,  84, 0,  0, 58,  WM_CHR_DIMEN,  10, 46, WM_REV_ROOM,   24, 42),

    WMP("WOOD KALIMB", WM_CAT_PLUCK, 36,  18, 48, 28,  6, 1,  0,  0,
        WM_LPG_BOTH, 38, 76, 22, 20, 1,  0, 28,  0, 34,  0, 22,  0,
        12, 30,  6,  0,  82, 0,  0, 68,  WM_CHR_DIMEN,  18, 52, WM_REV_SPRING, 28, 48),

    WMP("LIQUID PLCK", WM_CAT_PLUCK, 52, -16, 62, 18,  5, 0,  0, 12,
        WM_LPG_BOTH, 36, 74, 34, 16, 1,  0, 24,  0, 32,  0, 26,  0,
        18, 42, 14,  0,  80, 0,  0, 66,  WM_CHR_STUDIO, 20, 54, WM_REV_HALL,   30, 52),

    WMP("SERGE BELL",  WM_CAT_PLUCK, 46,   8, 58, 48,  7, 0, 22,  0,
        WM_LPG_VCA,  56, 84, 10, 34, 1,  0, 42,  0, 50,  0, 36,  0,
        10, 24, 12,  4,  78, 0,  0, 74,  WM_CHR_DIMEN,  18, 58, WM_REV_HALL,   36, 58),

    WMP("BAMBOO PING", WM_CAT_PLUCK, 22,  -8, 38, 44,  4, 0,  0,  0,
        WM_LPG_BOTH, 24, 58, 42, 12, 1,  0, 18,  0, 22,  0, 16,  0,
        16, 38,  8,  0,  88, 0,  0, 64,  WM_CHR_OFF,    16, 50, WM_REV_SPRING, 28, 44),

    WMP("GLASS KOTO",  WM_CAT_PLUCK, 62,  24, 68, 32, 10, 1, 14,  0,
        WM_LPG_BOTH, 42, 68, 18, 28, 1,  0, 34,  0, 36,  0, 28,  0,
        12, 32, 10,  4,  82, 0,  0, 70,  WM_CHR_STUDIO, 16, 52, WM_REV_HALL,   32, 54),

    WMP("ORGANIC HRP", WM_CAT_PLUCK, 32,  14, 44, 16,  5, 0,  0,  8,
        WM_LPG_BOTH, 52, 82, 12, 24, 1,  0, 44,  0, 48,  0, 34,  0,
        10, 22, 12,  0,  80, 0,  0, 76,  WM_CHR_DIMEN,  14, 56, WM_REV_HALL,   36, 58),

    WMP("STEEL DRUM",  WM_CAT_PLUCK, 56,  20, 54, 42,  6, 0, 18,  0,
        WM_LPG_BOTH, 34, 64, 24, 26, 1,  0, 28,  0, 28,  0, 24,  0,
        10, 36,  8,  6,  84, 0,  0, 62,  WM_CHR_STUDIO, 12, 46, WM_REV_SPRING, 24, 42),

    WMP("HOLLOW TINE", WM_CAT_PLUCK, 26,  -6, 46, 38, 12, 0,  0, 10,
        WM_LPG_BOTH, 46, 78, 16, 22, 1,  0, 38,  0, 42,  0, 26,  0,
         8, 26, 10,  4,  82, 0,  0, 64,  WM_CHR_STUDIO, 14, 52, WM_REV_ROOM,   26, 46),

    WMP("MALLET FOLD", WM_CAT_PLUCK, 64, -22, 70, 24,  8, 1,  0, 12,
        WM_LPG_BOTH, 32, 66, 28, 18, 1,  0, 26,  0, 28,  0, 22,  0,
        14, 34, 10,  0,  86, 0,  0, 60,  WM_CHR_OFF,    16, 48, WM_REV_SPRING, 26, 46),

    WMP("WARM ZITHER", WM_CAT_PLUCK, 48,  32, 52, 20,  4, 2, 10,  0,
        WM_LPG_BOTH, 44, 72, 20, 24, 1,  0, 36,  0, 38,  0, 30,  0,
        12, 30, 12,  6,  80, 0,  0, 68,  WM_CHR_DIMEN,  14, 50, WM_REV_ROOM,   28, 46),

    /* ============ P12 - P23: EVOLVING WEST-COAST PADS & SWELLS ============ */
    WMP("BERKELEY PD", WM_CAT_PAD,   34,  12, 36, 14,  5, 0,  0, 22,
        WM_LPG_LPF,  54, 74, 14, 24, 0, 30, 46, 88, 52, 36, 56, 46,
        24, 20, 32,  8,  56, 0,  0, 84,  WM_CHR_ENSEM,  14, 58, WM_REV_HALL,   38, 60),

    WMP("FOLD DRIFT",  WM_CAT_PAD,   48, -18, 44, 18,  4, 1, 10, 16,
        WM_LPG_LPF,  58, 78, 18, 22, 0, 36, 50, 86, 56, 42, 60, 40,
        34, 16, 46, 10,  54, 0,  0, 86,  WM_CHR_DIMEN,  18, 62, WM_REV_HALL,   40, 62),

    WMP("VELVET LPG",  WM_CAT_PAD,   24,   6, 30, 10,  2, 0,  0, 28,
        WM_LPG_BOTH, 60, 82, 12, 20, 0, 28, 44, 90, 50, 32, 52, 50,
        18, 18, 26,  8,  58, 0,  0, 82,  WM_CHR_ENSEM,  10, 54, WM_REV_HALL,   36, 58),

    WMP("GLASS CLOUD", WM_CAT_PAD,   42,  20, 38, 36, 13, 0, 18,  0,
        WM_LPG_VCA,  62, 84, 10, 36, 0, 38, 52, 84, 58, 44, 58, 36,
        26, 18, 38, 10,  52, 0,  0, 88,  WM_CHR_DIMEN,  20, 64, WM_REV_HALL,   42, 62),

    WMP("ANALOG MIST", WM_CAT_PAD,   38, -12, 34, 22,  0, 0,  0, 32,
        WM_LPG_LPF,  56, 76, 16, 18, 0, 34, 48, 88, 54, 40, 56, 42,
        28, 14, 34,  8,  56, 0,  0, 84,  WM_CHR_ENSEM,  16, 60, WM_REV_HALL,   38, 60),

    WMP("GOLDEN SINE", WM_CAT_PAD,   16,  14, 24,  8,  5, 0,  0, 18,
        WM_LPG_BOTH, 52, 80, 10, 26, 0, 22, 40, 90, 48, 28, 48, 54,
        14, 22, 22, 10,  62, 0,  0, 80,  WM_CHR_STUDIO, 12, 56, WM_REV_HALL,   34, 56),

    WMP("SOLAR HARP",  WM_CAT_PAD,   54,  18, 48, 26,  8, 0, 12, 10,
        WM_LPG_BOTH, 58, 86, 16, 28, 0, 14, 54, 72, 56, 18, 52, 34,
        22, 24, 34,  8,  66, 0,  0, 84,  WM_CHR_DIMEN,  18, 58, WM_REV_HALL,   38, 60),

    WMP("MORNING 259", WM_CAT_PAD,   40,   0, 42, 16,  4, 0,  0, 20,
        WM_LPG_LPF,  50, 72, 14, 24, 0, 24, 44, 86, 48, 28, 50, 44,
        20, 22, 30,  8,  60, 0,  0, 82,  WM_CHR_STUDIO, 14, 56, WM_REV_SPRING, 32, 54),

    WMP("UNCERTAIN P", WM_CAT_PAD,   50, -24, 46, 28,  3, 1, 14, 14,
        WM_LPG_LPF,  56, 78, 22, 22, 0, 32, 48, 86, 54, 36, 54, 38,
        62, 28, 42, 12,  56, 0,  0, 86,  WM_CHR_ENSEM,  18, 60, WM_REV_HALL,   38, 60),

    WMP("DREAM FOLD",  WM_CAT_PAD,   60,  16, 40, 20,  2, 0,  0, 22,
        WM_LPG_LPF,  58, 80, 14, 20, 0, 40, 54, 88, 60, 44, 62, 42,
        26, 16, 44, 10,  52, 0,  0, 88,  WM_CHR_ENSEM,  16, 62, WM_REV_HALL,   40, 62),

    WMP("TIDE SWELL",  WM_CAT_PAD,   36, -10, 52, 14,  5, 0,  0, 26,
        WM_LPG_BOTH, 64, 84, 18, 18, 0, 46, 52, 86, 62, 52, 60, 48,
        22, 14, 36,  8,  54, 0,  0, 86,  WM_CHR_DIMEN,  14, 58, WM_REV_HALL,   40, 62),

    WMP("WARM CHOIR",  WM_CAT_PAD,   44,  28, 28, 12,  8, 0,  0, 18,
        WM_LPG_LPF,  52, 74, 24, 26, 0, 28, 42, 90, 50, 32, 46, 60,
        16, 26, 22, 12,  58, 0,  0, 82,  WM_CHR_ENSEM,  10, 54, WM_REV_HALL,   38, 60),

    /* ============ P24 - P35: COMPLEX KEYS, FOLDING EPS & CHIMES ============ */
    WMP("WEST COAST",  WM_CAT_KEYS,  38,  14, 50, 24,  5, 0,  0, 12,
        WM_LPG_BOTH, 48, 72, 16, 26, 0,  0, 52, 46, 38,  0, 38, 22,
        10, 30, 14,  4,  80, 0,  0, 68,  WM_CHR_STUDIO, 14, 52, WM_REV_SPRING, 28, 48),

    WMP("FOLDING EP",  WM_CAT_KEYS,  30,  20, 48, 28, 12, 0,  0, 10,
        WM_LPG_BOTH, 52, 74, 14, 28, 0,  0, 56, 36, 38,  0, 34, 16,
         8, 34, 12,  4,  84, 0,  0, 66,  WM_CHR_STUDIO, 12, 50, WM_REV_ROOM,   26, 46),

    WMP("TUBE CHIMES", WM_CAT_KEYS,  36,   0, 52, 54,  7, 0, 26,  0,
        WM_LPG_VCA,  64, 86, 10, 38, 1,  0, 54,  0, 60,  0, 44,  0,
         8, 20, 10,  4,  76, 0,  0, 76,  WM_CHR_DIMEN,  14, 56, WM_REV_HALL,   38, 60),

    WMP("SILVER BELL", WM_CAT_KEYS,  42,  10, 54, 48, 13, 0, 20,  0,
        WM_LPG_VCA,  56, 82, 10, 36, 1,  0, 48,  0, 52,  0, 38,  0,
        10, 24, 12,  4,  78, 0,  0, 74,  WM_CHR_STUDIO, 16, 54, WM_REV_HALL,   36, 58),

    WMP("FM CLAVINET", WM_CAT_KEYS,  58, -28, 64, 34,  8, 3, 14, 10,
        WM_LPG_BOTH, 26, 42, 26, 32, 0,  0, 32, 16, 16,  0, 22, 10,
         6, 30,  0,  0,  88, 0,  0, 42,  WM_CHR_OFF,     0, 40, WM_REV_ROOM,   18, 32),

    WMP("CRYSTAL KEY", WM_CAT_KEYS,  46,  12, 56, 38, 10, 0, 16,  0,
        WM_LPG_BOTH, 50, 76, 14, 32, 0,  0, 54, 40, 44,  0, 40, 18,
        10, 28, 16,  4,  78, 0,  0, 72,  WM_CHR_DIMEN,  16, 54, WM_REV_HALL,   34, 56),

    WMP("BRONZE GONG", WM_CAT_KEYS,  68, -18, 66, 62,  6, 0, 42, 16,
        WM_LPG_VCA,  68, 88, 12, 34, 1,  2, 62,  0, 68,  2, 54,  0,
        14, 18, 18,  6,  78, 0,  0, 80,  WM_CHR_DIMEN,  14, 58, WM_REV_HALL,   40, 62),

    WMP("WARM ORGAN",  WM_CAT_KEYS,  34,  22, 14, 18,  8, 0,  0, 30,
        WM_LPG_LPF,  34, 48, 12, 40, 0,  0, 20, 92, 14,  0, 18, 84,
         8, 42, 12,  6,  24, 0,  0, 58,  WM_CHR_ENSEM,   0, 44, WM_REV_ROOM,   24, 42),

    WMP("HARMONIC EP", WM_CAT_KEYS,  44,  18, 52, 22, 10, 0,  0, 12,
        WM_LPG_BOTH, 54, 76, 14, 28, 0,  0, 58, 38, 42,  0, 38, 18,
        10, 32, 14,  6,  82, 0,  0, 68,  WM_CHR_STUDIO, 14, 52, WM_REV_SPRING, 26, 46),

    WMP("CELESTA 259", WM_CAT_KEYS,  24,   6, 40, 42, 14, 0, 12,  0,
        WM_LPG_VCA,  50, 78, 10, 36, 1,  0, 44,  0, 46,  0, 30,  0,
         8, 24,  8,  4,  78, 0,  0, 68,  WM_CHR_DIMEN,  12, 52, WM_REV_HALL,   34, 54),

    WMP("SYMMETRY KY", WM_CAT_KEYS,  56,  42, 48, 20,  5, 1,  0, 14,
        WM_LPG_BOTH, 46, 68, 18, 26, 0,  0, 48, 48, 36,  0, 36, 24,
        12, 30, 18,  4,  80, 0,  0, 66,  WM_CHR_STUDIO, 14, 50, WM_REV_SPRING, 26, 46),

    WMP("HOLLOW REED", WM_CAT_KEYS,  40,   0, 36, 30,  8, 1,  0, 10,
        WM_LPG_LPF,  40, 58, 22, 30, 0,  6, 32, 86, 26,  8, 34, 52,
        12, 44, 16, 14,  74, 0,  0, 56,  WM_CHR_STUDIO, 10, 48, WM_REV_ROOM,   26, 44),

    /* ============ P36 - P47: BASSES, LIQUID LEADS, MONO & INIT 259 ============ */
    WMP("BUCHLA BASS", WM_CAT_LEAD,  42,  14, 58, 22,  2, 0,  0, 56,
        WM_LPG_BOTH, 34, 52, 24, 18, 0,  0, 38, 62, 18,  0, 26, 16,
         8, 28,  6,  0,  84, 2,  8, 16,  WM_CHR_OFF,     0, 38, WM_REV_ROOM,   12, 26),

    WMP("RUBBER SUB",  WM_CAT_LEAD,  28,   8, 46, 14,  0, 0,  0, 74,
        WM_LPG_BOTH, 38, 60, 30, 14, 0,  0, 42, 68, 20,  0, 28, 14,
         6, 26,  8,  0,  80, 2, 12, 12,  WM_CHR_OFF,     0, 38, WM_REV_OFF,     0, 26),

    WMP("FOLDING BSS", WM_CAT_LEAD,  62, -20, 68, 26,  5, 1,  0, 48,
        WM_LPG_BOTH, 32, 48, 28, 20, 0,  0, 36, 56, 16,  0, 26, 18,
        10, 34, 12,  0,  86, 2, 10, 18,  WM_CHR_OFF,     0, 38, WM_REV_ROOM,   14, 28),

    WMP("ACID FOLDER", WM_CAT_LEAD,  76,  28, 78, 18,  2, 2,  0, 36,
        WM_LPG_LPF,  28, 40, 48, 18, 0,  0, 30, 44, 14,  0, 22, 12,
        12, 36, 14,  0,  88, 2, 16, 18,  WM_CHR_OFF,    14, 46, WM_REV_ROOM,   16, 30),

    WMP("LIQUID LEAD", WM_CAT_LEAD,  54,  18, 56, 24,  5, 0,  0, 16,
        WM_LPG_LPF,  44, 64, 28, 28, 0,  2, 34, 86, 28,  4, 34, 42,
        14, 46, 18, 16,  76, 2, 22, 42,  WM_CHR_STUDIO, 18, 54, WM_REV_SPRING, 26, 46),

    WMP("SERGE LEAD",  WM_CAT_LEAD,  72, -24, 62, 32,  4, 1, 14, 18,
        WM_LPG_LPF,  42, 60, 24, 32, 0,  2, 32, 88, 26,  4, 32, 48,
        18, 42, 22, 14,  74, 2, 20, 44,  WM_CHR_DIMEN,  18, 52, WM_REV_HALL,   28, 48),

    WMP("TZ-FM SOLO",  WM_CAT_LEAD,  46,  10, 50, 52,  5, 0, 12, 12,
        WM_LPG_LPF,  46, 62, 20, 34, 0,  2, 36, 86, 30,  6, 38, 46,
        12, 48, 16, 18,  78, 2, 18, 40,  WM_CHR_STUDIO, 18, 54, WM_REV_HALL,   28, 50),

    WMP("WOODY FLUTE", WM_CAT_LEAD,  20,  -8, 26, 16,  5, 0,  0,  0,
        WM_LPG_BOTH, 42, 66, 14, 28, 0,  8, 30, 88, 28, 10, 32, 54,
        14, 48, 12, 20,  76, 2, 12, 44,  WM_CHR_STUDIO, 14, 54, WM_REV_HALL,   32, 54),

    WMP("SOFT HORNS",  WM_CAT_LEAD,  48,  24, 54, 18,  2, 2,  0, 22,
        WM_LPG_LPF,  44, 62, 18, 24, 0, 10, 36, 84, 30, 12, 38, 44,
        12, 38, 12, 10,  76, 0,  0, 68,  WM_CHR_DIMEN,  10, 48, WM_REV_HALL,   30, 52),

    WMP("SYNC FOLDER", WM_CAT_LEAD,  82,  34, 70, 44,  8, 2, 18, 24,
        WM_LPG_LPF,  40, 56, 26, 34, 0,  2, 32, 86, 26,  4, 30, 40,
        14, 44, 20, 14,  76, 1, 18, 70,  WM_CHR_STUDIO, 16, 52, WM_REV_SPRING, 26, 46),

    WMP("WEST GLIDE",  WM_CAT_LEAD,  58, -14, 48, 28,  4, 0, 10, 26,
        WM_LPG_BOTH, 52, 74, 22, 26, 0,  6, 40, 88, 36,  8, 42, 50,
        24, 36, 28, 14,  72, 1, 32, 74,  WM_CHR_DIMEN,  18, 56, WM_REV_HALL,   34, 56),

    WMP("INIT 259",    WM_CAT_LEAD,  24,   0, 36, 12,  5, 0,  0, 10,
        WM_LPG_BOTH, 42, 64, 14, 24, 0,  0, 44, 64, 30,  0, 34, 24,
         8, 32,  8,  4,  76, 0,  0, 56,  WM_CHR_STUDIO, 10, 50, WM_REV_SPRING, 24, 44)
};
