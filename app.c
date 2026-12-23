/* SPDX-License-Identifier: MPL-2.0 */
/* WestMaestro: West-Coast Buchla 259 Wavefolder + 292 Vactrol LPG Polysynth for M-VAVE FM-1.
 *
 * 1970s Don Buchla 200 Brushed Anodized Slate, Silver & Color-Coded Banana-Jack UI:
 *   - Live Buchla 259 Wavefolder Oscilloscope showing real-time wavefolding, symmetry & TZ-FM
 *   - Glowing warm-amber CdS Vactrol optocoupler lamp + 6 voice LEDs
 *   - Color-coded Buchla banana-jack accents: Red (Fold), Blue (FM), Yellow (LPG), Violet (FX/Uncert)
 *   - 48 Musical West-Coast Factory Presets (P00..P47) + 64 Saveable User Slots (U00..U63)
 *   - Full USB-MIDI, TRS MIDI IN, BLE-MIDI (own stack), USB Audio, velocity + poly aftertouch */

#include "fastmath.h"
#include "wm_dsp.h"
#include "wm_presets.h"

/* ------------------- 1970s Buchla 200 Anodized Slate & Banana-Jack Palette --- */
#define WM_BG       RGB(22, 25, 32)      /* brushed dark-slate anodized panel */
#define WM_DEEP     RGB(11, 14, 19)      /* recessed lab oscilloscope CRT */
#define WM_GRID     RGB(26, 34, 44)      /* CRT graticule */
#define WM_CARD     RGB(32, 37, 48)      /* satin anodized module card */
#define WM_CARD_HI  RGB(48, 56, 74)      /* active turned card */
#define WM_HDR      RGB(40, 46, 58)      /* brushed aluminum card header */
#define WM_SILVER   RGB(198, 206, 220)   /* machined aluminum faceplate trim */
#define WM_BORDER   RGB(82, 92, 112)     /* crisp panel ruling */
#define WM_MUTED    RGB(146, 156, 174)   /* etched silver secondary text */
#define WM_DIM      RGB(78, 86, 102)     /* inactive legend */

/* Iconic Buchla Color-Coded Banana-Jack Accents */
#define WM_RED      RGB(255, 92, 78)     /* Red Banana: Wavefolder & Timbre */
#define WM_BLUE     RGB(82, 168, 255)    /* Blue Banana: Complex TZ-FM & Modulator */
#define WM_YELLOW   RGB(255, 212, 77)    /* Yellow Banana: Buchla 292 Vactrol LPG */
#define WM_VIOLET   RGB(200, 130, 255)   /* Violet Banana: 266 Uncertainty & Spring FX */
#define WM_CYAN     RGB(86, 240, 224)    /* Oscilloscope phosphor trace */
#define WM_EMERALD  RGB(84, 232, 158)    /* User bank U00..U63 & demo glow */
#define WM_WHITE    RGB(244, 246, 252)   /* Crisp white legend */

/* -------------------------------------------------------- flash persistence --- */
#define WM_SET_MAGIC   0x574D3031u       /* "WM01" */
#define WM_USER_MAGIC  0x574D5531u       /* "WMU1" */
#define WM_USER_HALF   32u
#define WM_TOTAL_SLOTS (WM_NFACTORY + WM_NUSER) /* 112 total (0..47=P00..P47, 48..111=U00..U63) */

typedef struct {
    uint32_t magic;
    int8_t   octave;
    uint8_t  slot;
    uint8_t  midi_ch;
    uint8_t  vel_curve;
    uint8_t  bend_range;
    uint8_t  prs_dest;                   /* 0=OFF, 1=FOLD, 2=LPG, 3=BOTH */
    uint8_t  ble_off;
    uint8_t  rsv;
} wm_settings_t;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t count;
    uint32_t rsv;
    wm_preset_t p[WM_USER_HALF];
} wm_user_bank_t;

_Static_assert(sizeof(wm_user_bank_t) <= PLAT_STORE_MAX, "wm_user_bank_t fits in store object");

static wm_settings_t set;
static wm_user_bank_t user_a PLAT_POOL;
static wm_user_bank_t user_b PLAT_POOL;

static wm_preset_t edit_p;
static wm_preset_t saved_copy;
static uint8_t dirty;
static uint8_t comparing;
static uint8_t save_mode;
static uint8_t save_slot;
static uint8_t save_name_idx;

/* -------------------------------------------------------------- UI pages --- */
enum {
    PG_HOME = 0,
    PG_FOLD,                             /* EDIT 1/2: Wavefold, Symmetry, Fold Env, Sub Oct */
    PG_FM,                               /* EDIT 2/2: FM Index, FM Ratio, Mod Wave, Ring Mod */
    PG_LPG,                              /* SEL  1/2: LPG Mode, LPG Decay, Vact Ring, LPG Reso */
    PG_UNC,                              /* SEL  2/2: LPG Offs, Uncertainty, Vel Sens, Spread */
    PG_ENV1,                             /* ENV  1/2: 281 Amp Atk, Dec, Sus, Rel */
    PG_ENV2,                             /* ENV  2/2: 281 Timb Atk, Dec, Sus, Strike Mode */
    PG_FX1,                              /* FX   1/2: Reverb Mode, Rev Mix, Rev Size, Chorus */
    PG_FX2,                              /* FX   2/2: BBD Delay, Dly Time, Voice, Glide */
    PG_LFO,                              /* LFO     : LFO Rate, Fold LFO, Vib Depth, Uncert */
    PG_GLO,                              /* GLO     : MIDI Ch, Vel Curve, Bend, Pressure */
    PG_COUNT
};

static const char *const PG_NAME[PG_COUNT] = {
    "HOME", "WAVEFOLD", "COMPLEX", "LPG 292", "UNCERT",
    "281 AMP", "281 TIMB", "FX 1/2", "FX 2/2", "MOD/266", "GLOBAL"
};

static const char *const RATIO_STR[WM_NRATIOS] = {
    "0.50x", "0.75x", "1.00x", "1.41x",
    "1.50x", "2.00x", "2.41x", "2.76x",
    "3.00x", "3.50x", "4.00x", "4.71x",
    "5.00x", "5.40x", "6.00x", "7.00x"
};
static const char *const MODW_STR[WM_NMODW]   = { "SINE", "TRI", "SAW", "PULSE" };
static const char *const LPG_STR[WM_NLPG]     = { "BOTH", "LPF", "VCA" };
static const char *const STRK_STR[2]          = { "GATE", "PLUCK" };
static const char *const CHR_STR[WM_NCHR]     = { "OFF", "STUDIO", "DIMEN", "ENSEM" };
static const char *const REV_STR[WM_NREV]     = { "OFF", "SPRING", "ROOM", "HALL" };
static const char *const CAT_STR[4]           = { "PLUCK", "PAD", "KEYS", "LEAD" };
static const char *const VMODE_STR[3]         = { "POLY 6", "UNI 3", "MONO" };
static const char *const VCURVE_STR[3]        = { "SOFT", "NORM", "HARD" };
static const char *const PRS_STR[4]           = { "OFF", "FOLD", "LPG", "BOTH" };

static const char *const USER_NAMES[13] = {
    "(KEEP)", "USER 259", "USER LPG", "USER BONGO", "USER FOLD",
    "USER SERGE", "USER BELL", "USER PAD", "USER PLUCK", "USER BASS",
    "USER LEAD", "USER CHIME", "WEST COAST"
};

static struct {
    uint8_t  page;
    uint8_t  redraw;
    uint32_t keys, btn;
    uint8_t  vel[NKEYS], prs[NKEYS];
    int32_t  key_note[NKEYS];
    uint32_t rec_t;
    uint32_t turned_at[4];
    char     msg[2][24];
    uint32_t msg_until;
    uint32_t cpu_pct;
} ui;

static volatile uint32_t midi_rx_cnt;
static volatile uint8_t  midi_pc_pending;
static volatile uint8_t  midi_pc_val;
static volatile uint8_t  midi_cc_dirty;

/* --------------------------------------------------------- string helpers --- */
static void s_cat(char *d, const char *s)
{
    while (*d) d++;
    while (*s) *d++ = *s++;
    *d = 0;
}

static void s_copy(char *d, const char *s, uint32_t max)
{
    uint32_t i;
    for (i = 0; i + 1u < max && s && s[i]; i++) d[i] = s[i];
    d[i] = 0;
}

static void s_int(int32_t v, char *b)
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0) *b++ = '-';
    while (n) *b++ = t[--n];
    *b = 0;
}

static void s_signed(int32_t v, char *b)
{
    if (v > 0) { *b++ = '+'; s_int(v, b); }
    else s_int(v, b);
}

static void s_slot_tag(uint32_t slot, char *b)
{
    uint32_t n = (slot < WM_NFACTORY) ? slot : (slot - WM_NFACTORY);
    b[0] = (slot < WM_NFACTORY) ? 'P' : 'U';
    b[1] = (char)('0' + (n / 10u) % 10u);
    b[2] = (char)('0' + n % 10u);
    b[3] = 0;
}

/* ------------------------------------------------------ preset persistence --- */
static wm_preset_t *user_ptr(uint32_t uidx)
{
    uidx &= 63u;
    if (uidx < WM_USER_HALF) return &user_a.p[uidx];
    return &user_b.p[uidx - WM_USER_HALF];
}

static const wm_preset_t *slot_ptr(uint32_t slot)
{
    if (slot < WM_NFACTORY) return &WM_FACTORY[slot];
    return user_ptr(slot - WM_NFACTORY);
}

static void init_user_slot(wm_preset_t *dst, uint32_t uidx)
{
    *dst = WM_FACTORY[WM_NFACTORY - 1u];
    dst->name[0] = 'U'; dst->name[1] = 'S'; dst->name[2] = 'E'; dst->name[3] = 'R';
    dst->name[4] = ' ';
    dst->name[5] = (char)('0' + (uidx / 10u) % 10u);
    dst->name[6] = (char)('0' + uidx % 10u);
    dst->name[7] = 0;
}

static void user_banks_default(void)
{
    uint32_t i;
    user_a.magic = WM_USER_MAGIC; user_a.version = 1u; user_a.count = WM_USER_HALF; user_a.rsv = 0u;
    user_b.magic = WM_USER_MAGIC; user_b.version = 1u; user_b.count = WM_USER_HALF; user_b.rsv = 0u;
    for (i = 0; i < WM_NUSER; i++) init_user_slot(user_ptr(i), i);
}

static void settings_defaults(void)
{
    set.magic = WM_SET_MAGIC;
    set.octave = 0;
    set.slot = 0u;
    set.midi_ch = 0u;
    set.vel_curve = 1u;
    set.bend_range = 2u;
    set.prs_dest = 1u;
    set.ble_off = 0u;
    set.rsv = 0u;
}

static void sanitize_preset(wm_preset_t *p)
{
    p->name[11] = 0;
    if (p->cat > 3u) p->cat = WM_CAT_PLUCK;
    if (p->fold > 100u) p->fold = 36u;
    if (p->sym < -50) p->sym = -50;
    if (p->sym > 50)  p->sym = 50;
    if (p->fold_env > 100u) p->fold_env = 45u;
    if (p->fm_idx > 100u) p->fm_idx = 20u;
    if (p->fm_ratio >= WM_NRATIOS) p->fm_ratio = 5u;
    if (p->mod_wave >= WM_NMODW) p->mod_wave = 0u;
    if (p->ring_mod > 100u) p->ring_mod = 0u;
    if (p->sub_lvl > 100u) p->sub_lvl = 12u;
    if (p->lpg_mode >= WM_NLPG) p->lpg_mode = 0u;
    if (p->lpg_dec > 100u) p->lpg_dec = 42u;
    if (p->vact_ring > 100u) p->vact_ring = 64u;
    if (p->lpg_reso > 100u) p->lpg_reso = 16u;
    if (p->lpg_offs > 100u) p->lpg_offs = 20u;
    if (p->strike_mode > 1u) p->strike_mode = 0u;
    if (p->amp_atk > 100u) p->amp_atk = 0u;
    if (p->amp_dec > 100u) p->amp_dec = 44u;
    if (p->amp_sus > 100u) p->amp_sus = 64u;
    if (p->amp_rel > 100u) p->amp_rel = 30u;
    if (p->timb_atk > 100u) p->timb_atk = 0u;
    if (p->timb_dec > 100u) p->timb_dec = 34u;
    if (p->timb_sus > 100u) p->timb_sus = 24u;
    if (p->uncert > 100u) p->uncert = 10u;
    if (p->lfo_rate > 100u) p->lfo_rate = 30u;
    if (p->fold_lfo > 100u) p->fold_lfo = 10u;
    if (p->vib_depth > 100u) p->vib_depth = 4u;
    if (p->vel_sens > 100u) p->vel_sens = 78u;
    if (p->voice_mode > 2u) p->voice_mode = 0u;
    if (p->glide > 100u) p->glide = 0u;
    if (p->spread > 100u) p->spread = 60u;
    if (p->chr_mode >= WM_NCHR) p->chr_mode = 1u;
    if (p->dly_mix > 100u) p->dly_mix = 12u;
    if (p->dly_time > 100u) p->dly_time = 50u;
    if (p->rev_mode >= WM_NREV) p->rev_mode = 1u;
    if (p->rev_mix > 100u) p->rev_mix = 26u;
    if (p->rev_size > 100u) p->rev_size = 46u;
}

static void load_slot(uint32_t slot)
{
    if (slot >= WM_TOTAL_SLOTS) slot = 0u;
    set.slot = (uint8_t)slot;
    edit_p = *slot_ptr(slot);
    sanitize_preset(&edit_p);
    saved_copy = edit_p;
    dirty = 0u;
    comparing = 0u;
    save_mode = 0u;
    wm_dsp_set_preset(&edit_p);
    ui.redraw = 1u;
}

static void store_load_all(void)
{
    uint32_t i;
    if (plat_store_load(OBJ_SETTINGS, &set, sizeof set) != (int)sizeof set || set.magic != WM_SET_MAGIC
        || set.octave < -2 || set.octave > 2 || set.slot >= WM_TOTAL_SLOTS || set.midi_ch > 16u
        || set.vel_curve > 2u || set.bend_range < 1u || set.bend_range > 12u
        || set.prs_dest > 3u || set.ble_off > 1u) {
        settings_defaults();
    }
    user_banks_default();
    if (plat_store_load(OBJ_USER_A, &user_a, sizeof user_a) != (int)sizeof user_a
        || user_a.magic != WM_USER_MAGIC || user_a.count != WM_USER_HALF) {
        user_a.magic = WM_USER_MAGIC; user_a.version = 1u; user_a.count = WM_USER_HALF; user_a.rsv = 0u;
        for (i = 0; i < WM_USER_HALF; i++) init_user_slot(&user_a.p[i], i);
    }
    if (plat_store_load(OBJ_USER_B, &user_b, sizeof user_b) != (int)sizeof user_b
        || user_b.magic != WM_USER_MAGIC || user_b.count != WM_USER_HALF) {
        user_b.magic = WM_USER_MAGIC; user_b.version = 1u; user_b.count = WM_USER_HALF; user_b.rsv = 0u;
        for (i = 0; i < WM_USER_HALF; i++) init_user_slot(&user_b.p[i], WM_USER_HALF + i);
    }
}

int wm_ble_off(void) { return set.ble_off; }

/* ------------------------------------------------------------- MIDI input --- */
static void midi_in_poll(void)
{
    uint32_t pkt;
    int port;
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu;
        uint32_t d1 = (pkt >> 16) & 0x7Fu;
        uint32_t d2 = (pkt >> 24) & 0x7Fu;
        uint32_t cmd = st & 0xF0u;
        uint32_t ch = (st & 0x0Fu) + 1u;
        (void)port;

        if (st >= 0xF8u) continue;
        if (set.midi_ch != 0u && ch != set.midi_ch) continue;
        midi_rx_cnt++;

        if (cmd == 0x90u && d2 > 0u) {
            wm_dsp_note_on((int32_t)d1, (uint8_t)d2);
        } else if (cmd == 0x80u || (cmd == 0x90u && d2 == 0u)) {
            wm_dsp_note_off((int32_t)d1);
        } else if (cmd == 0xA0u) {
            wm_dsp_poly_pressure((int32_t)d1, (uint8_t)d2);
        } else if (cmd == 0xD0u) {
            wm_dsp_channel_pressure((uint8_t)d1);
        } else if (cmd == 0xE0u) {
            wm_dsp_pitch_bend(((int32_t)d1 | ((int32_t)d2 << 7)) - 8192);
        } else if (cmd == 0xC0u) {
            if (d1 < WM_TOTAL_SLOTS) {
                midi_pc_val = (uint8_t)d1;
                midi_pc_pending = 1u;
            }
        } else if (cmd == 0xB0u) {
            uint8_t pct = (uint8_t)((d2 * 100u + 63u) / 127u);
            if (d1 == 1u)       wm_dsp_mod_wheel((uint8_t)d2);
            else if (d1 == 64u) wm_dsp_sustain(d2 >= 64u ? 1u : 0u);
            else if (d1 == 120u || d1 == 123u) wm_dsp_all_notes_off();
            else if (d1 == 70u) { edit_p.fold     = pct; midi_cc_dirty = 1u; }
            else if (d1 == 71u) { edit_p.fm_idx   = pct; midi_cc_dirty = 1u; }
            else if (d1 == 72u) { edit_p.lpg_dec  = pct; midi_cc_dirty = 1u; }
            else if (d1 == 73u) { edit_p.vact_ring = pct; midi_cc_dirty = 1u; }
            else if (d1 == 74u) { edit_p.lpg_offs = pct; midi_cc_dirty = 1u; }
            else if (d1 == 91u) { edit_p.rev_mix  = pct; midi_cc_dirty = 1u; }
            if (midi_cc_dirty) wm_dsp_set_preset(&edit_p);
        }
    }
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    midi_in_poll();
    wm_dsp_render(lr, n, master_q12);
}

void app_panic(void) { wm_dsp_panic(); }

void app_init(void)
{
    uint32_t i;
    for (i = 0; i < NKEYS; i++) ui.key_note[i] = -1;
    wm_dsp_init();
    store_load_all();
    wm_dsp_set_global(set.bend_range, set.vel_curve, set.prs_dest);
    load_slot(set.slot);
}

/* ----------------------------------------------------------- app_say / TTS --- */
void app_say(const char *a, const char *b)
{
    char t[48];
    s_copy(ui.msg[0], a, 24u);
    s_copy(ui.msg[1], b, 24u);
    ui.msg_until = plat_ms() + 1150u;
    ui.redraw = 1u;
    if (ann_on()) {
        t[0] = 0;
        s_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) { s_cat(t, " "); s_cat(t, ui.msg[1]); }
        ann_say(t, 0, ANN_NOW);
    }
}

static void speak(void)
{
    if (ann_on() && ann_where()) {
        char t[96], tag[6];
        s_slot_tag(set.slot, tag);
        t[0] = 0;
        s_cat(t, "WestMaestro "); s_cat(t, tag); s_cat(t, " ");
        s_cat(t, edit_p.name); s_cat(t, ". "); s_cat(t, PG_NAME[ui.page]);
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

/* --------------------------------------------------- parameter adjustment --- */
static void apply_edit(const char *lbl, const char *val)
{
    if (comparing) { comparing = 0u; saved_copy = *slot_ptr(set.slot); }
    dirty = 1u;
    wm_dsp_set_preset(&edit_p);
    app_say(lbl, val);
}

static int32_t adj_u8(uint8_t *p, int32_t d, int32_t lo, int32_t hi)
{
    int32_t v = clamp((int32_t)*p + d, lo, hi);
    *p = (uint8_t)v;
    return v;
}

static int32_t adj_i8(int8_t *p, int32_t d, int32_t lo, int32_t hi)
{
    int32_t v = clamp((int32_t)*p + d, lo, hi);
    *p = (int8_t)v;
    return v;
}

static void turn_knob(uint32_t k, int32_t d)
{
    char b[16];
    int32_t v;
    int32_t step = d;
    if (d > 2 || d < -2) step = d * 2;
    ui.turned_at[k] = plat_ms();

    if (save_mode) {
        if (k == 0u) {
            int32_t ni = (int32_t)save_name_idx + d;
            while (ni < 0) ni += 13;
            while (ni >= 13) ni -= 13;
            save_name_idx = (uint8_t)ni;
            ui.redraw = 1u;
        }
        return;
    }

    switch (ui.page) {
    case PG_HOME:
        if (k == 0u) {
            v = adj_u8(&edit_p.fold, step * 2, 0, 100);
            s_int(v, b); apply_edit("WAVEFOLD", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.fm_idx, step * 2, 0, 100);
            s_int(v, b); apply_edit("FM INDEX", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.lpg_dec, step * 2, 0, 100);
            s_int(v, b); apply_edit("LPG DEC", b);
        } else {
            v = adj_u8(&edit_p.rev_mix, step * 2, 0, 100);
            s_int(v, b); apply_edit("REVERB", b);
        }
        break;

    case PG_FOLD:
        if (k == 0u) {
            v = adj_u8(&edit_p.fold, step * 2, 0, 100);
            s_int(v, b); apply_edit("WAVEFOLD", b);
        } else if (k == 1u) {
            v = adj_i8(&edit_p.sym, step, -50, 50);
            s_signed(v, b); apply_edit("SYMMETRY", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.fold_env, step * 2, 0, 100);
            s_int(v, b); apply_edit("FOLD ENV", b);
        } else {
            v = adj_u8(&edit_p.sub_lvl, step * 2, 0, 100);
            s_int(v, b); apply_edit("SUB OCT", b);
        }
        break;

    case PG_FM:
        if (k == 0u) {
            v = adj_u8(&edit_p.fm_idx, step * 2, 0, 100);
            s_int(v, b); apply_edit("FM INDEX", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.fm_ratio, d, 0, (int32_t)WM_NRATIOS - 1);
            apply_edit("FM RATIO", RATIO_STR[v]);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.mod_wave, d, 0, (int32_t)WM_NMODW - 1);
            apply_edit("MOD WAVE", MODW_STR[v]);
        } else {
            v = adj_u8(&edit_p.ring_mod, step * 2, 0, 100);
            s_int(v, b); apply_edit("RING MOD", b);
        }
        break;

    case PG_LPG:
        if (k == 0u) {
            v = adj_u8(&edit_p.lpg_mode, d, 0, (int32_t)WM_NLPG - 1);
            apply_edit("LPG MODE", LPG_STR[v]);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.lpg_dec, step * 2, 0, 100);
            s_int(v, b); apply_edit("LPG DEC", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.vact_ring, step * 2, 0, 100);
            s_int(v, b); apply_edit("VACT RNG", b);
        } else {
            v = adj_u8(&edit_p.lpg_reso, step * 2, 0, 100);
            s_int(v, b); apply_edit("LPG RESO", b);
        }
        break;

    case PG_UNC:
        if (k == 0u) {
            v = adj_u8(&edit_p.lpg_offs, step * 2, 0, 100);
            s_int(v, b); apply_edit("LPG OFFS", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.uncert, step * 2, 0, 100);
            s_int(v, b); apply_edit("UNCERT", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.vel_sens, step * 2, 0, 100);
            s_int(v, b); apply_edit("VEL SENS", b);
        } else {
            v = adj_u8(&edit_p.spread, step * 2, 0, 100);
            s_int(v, b); apply_edit("SPREAD", b);
        }
        break;

    case PG_ENV1:
        if (k == 0u) {
            v = adj_u8(&edit_p.amp_atk, step * 2, 0, 100);
            s_int(v, b); apply_edit("AMP ATK", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.amp_dec, step * 2, 0, 100);
            s_int(v, b); apply_edit("AMP DEC", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.amp_sus, step * 2, 0, 100);
            s_int(v, b); apply_edit("AMP SUS", b);
        } else {
            v = adj_u8(&edit_p.amp_rel, step * 2, 0, 100);
            s_int(v, b); apply_edit("AMP REL", b);
        }
        break;

    case PG_ENV2:
        if (k == 0u) {
            v = adj_u8(&edit_p.timb_atk, step * 2, 0, 100);
            s_int(v, b); apply_edit("TIMB ATK", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.timb_dec, step * 2, 0, 100);
            s_int(v, b); apply_edit("TIMB DEC", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.timb_sus, step * 2, 0, 100);
            s_int(v, b); apply_edit("TIMB SUS", b);
        } else {
            v = adj_u8(&edit_p.strike_mode, d, 0, 1);
            apply_edit("281 MODE", STRK_STR[v]);
        }
        break;

    case PG_FX1:
        if (k == 0u) {
            v = adj_u8(&edit_p.rev_mode, d, 0, (int32_t)WM_NREV - 1);
            if (v > 0 && edit_p.rev_mix < 15u) edit_p.rev_mix = 26u;
            apply_edit("REVERB", REV_STR[v]);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.rev_mix, step * 2, 0, 100);
            s_int(v, b); apply_edit("REV MIX", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.rev_size, step * 2, 0, 100);
            s_int(v, b); apply_edit("REV SIZE", b);
        } else {
            v = adj_u8(&edit_p.chr_mode, d, 0, (int32_t)WM_NCHR - 1);
            apply_edit("CHORUS", CHR_STR[v]);
        }
        break;

    case PG_FX2:
        if (k == 0u) {
            v = adj_u8(&edit_p.dly_mix, step * 2, 0, 100);
            s_int(v, b); apply_edit("BBD DLY", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.dly_time, step * 2, 0, 100);
            s_int(55 + (v * 303) / 100, b); s_cat(b, "ms");
            apply_edit("DLY TIME", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.voice_mode, d, 0, 2);
            wm_dsp_all_notes_off();
            apply_edit("VOICE", VMODE_STR[v]);
        } else {
            v = adj_u8(&edit_p.glide, step * 2, 0, 100);
            s_int(v, b); apply_edit("GLIDE", b);
        }
        break;

    case PG_LFO:
        if (k == 0u) {
            v = adj_u8(&edit_p.lfo_rate, step * 2, 0, 100);
            s_int(v, b); apply_edit("LFO RATE", b);
        } else if (k == 1u) {
            v = adj_u8(&edit_p.fold_lfo, step * 2, 0, 100);
            s_int(v, b); apply_edit("FOLD LFO", b);
        } else if (k == 2u) {
            v = adj_u8(&edit_p.vib_depth, step * 2, 0, 100);
            s_int(v, b); apply_edit("VIB DPTH", b);
        } else {
            v = adj_u8(&edit_p.uncert, step * 2, 0, 100);
            s_int(v, b); apply_edit("UNCERT", b);
        }
        break;

    case PG_GLO:
        if (k == 0u) {
            v = adj_u8(&set.midi_ch, d, 0, 16);
            if (v == 0) app_say("MIDI CH", "OMNI");
            else { s_int(v, b); app_say("MIDI CH", b); }
        } else if (k == 1u) {
            v = adj_u8(&set.vel_curve, d, 0, 2);
            wm_dsp_set_global(set.bend_range, set.vel_curve, set.prs_dest);
            app_say("VEL CRV", VCURVE_STR[v]);
        } else if (k == 2u) {
            v = adj_u8(&set.bend_range, d, 1, 12);
            wm_dsp_set_global(set.bend_range, set.vel_curve, set.prs_dest);
            s_int(v, b); s_cat(b, " ST");
            app_say("BEND", b);
        } else {
            v = adj_u8(&set.prs_dest, d, 0, 3);
            wm_dsp_set_global(set.bend_range, set.vel_curve, set.prs_dest);
            app_say("PRESSURE", PRS_STR[v]);
        }
        break;

    default:
        break;
    }
}

static void save_confirm_write(void)
{
    int rc_p, rc_s;
    char tag[6];
    if (save_name_idx > 0u && save_name_idx < 13u)
        s_copy(edit_p.name, USER_NAMES[save_name_idx], 12u);

    *user_ptr(save_slot) = edit_p;
    set.slot = (uint8_t)(WM_NFACTORY + save_slot);
    saved_copy = edit_p;
    comparing = 0u;
    save_mode = 0u;

    wm_dsp_all_notes_off();
    if (save_slot < WM_USER_HALF)
        rc_p = plat_store_save(OBJ_USER_A, &user_a, sizeof user_a);
    else
        rc_p = plat_store_save(OBJ_USER_B, &user_b, sizeof user_b);
    rc_s = plat_store_save(OBJ_SETTINGS, &set, sizeof set);

    s_slot_tag(set.slot, tag);
    if (rc_p == 0 && rc_s == 0) {
        dirty = 0u;
        app_say("STORED", tag);
    } else {
        app_say("SAVE", "FAILED");
    }
}

/* ----------------------------------------------------------- input handler --- */
static void input(void)
{
    uint32_t keys, btn = plat_buttons(), k;
    int32_t e;

    if (midi_pc_pending) {
        uint8_t pc = midi_pc_val;
        midi_pc_pending = 0u;
        load_slot(pc);
        {
            char tag[6];
            s_slot_tag(pc, tag);
            app_say(tag, edit_p.name);
        }
    }
    if (midi_cc_dirty) {
        midi_cc_dirty = 0u;
        dirty = 1u;
        ui.redraw = 1u;
    }

    touch_poll();
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {
        uint32_t bit = 1u << k;
        if ((keys & bit) && !(ui.keys & bit)) {
            uint32_t v = touch_vel(k);
            int32_t note = 53 + (int32_t)k + 12 * set.octave;
            ui.vel[k] = (uint8_t)v;
            ui.prs[k] = 0u;
            ui.key_note[k] = note;
            wm_dsp_note_on(note, (uint8_t)v);
            plat_midi_send(0x09u | (0x90u << 8) | ((uint32_t)note << 16) | (v << 24), TO_USB | TO_BLE);
        } else if (!(keys & bit) && (ui.keys & bit)) {
            int32_t note = ui.key_note[k];
            ui.prs[k] = 0u;
            ui.key_note[k] = -1;
            if (note >= 0) {
                wm_dsp_note_off(note);
                plat_midi_send(0x08u | (0x80u << 8) | ((uint32_t)note << 16), TO_USB | TO_BLE);
            }
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {
            int32_t note = ui.key_note[k];
            ui.prs[k] = touch_pressure(k);
            if (note >= 0) {
                wm_dsp_poly_pressure(note, ui.prs[k]);
                plat_midi_send(0x0Au | (0xA0u << 8) | ((uint32_t)note << 16) | ((uint32_t)ui.prs[k] << 24),
                               TO_USB | TO_BLE);
            }
            ui.redraw = 1u;
        }
    }

    for (k = 0; k < NB; k++) {
        uint32_t bit = 1u << k;
        if (!(btn & bit) || (ui.btn & bit)) continue;

        if (save_mode && k != B_SAVE) {
            save_mode = 0u;
            app_say("SAVE", "CANCEL");
            continue;
        }

        if (k == B_HOME) {
            ui.page = PG_HOME; ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_EDIT) {
            ui.page = (ui.page == PG_FOLD) ? PG_FM : PG_FOLD;
            ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_SEL) {
            ui.page = (ui.page == PG_LPG) ? PG_UNC : PG_LPG;
            ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_ENV) {
            ui.page = (ui.page == PG_ENV1) ? PG_ENV2 : PG_ENV1;
            ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_FX) {
            ui.page = (ui.page == PG_FX1) ? PG_FX2 : PG_FX1;
            ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_LFO) {
            ui.page = PG_LFO; ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_GLO) {
            ui.page = PG_GLO; ui.msg_until = 0u; ui.redraw = 1u;
        } else if (k == B_OCTDN || k == B_OCTUP) {
            int32_t o = clamp(set.octave + (k == B_OCTUP ? 1 : -1), -2, 2);
            if (o != set.octave) {
                char b[6];
                set.octave = (int8_t)o;
                s_signed(o, b);
                app_say("OCTAVE", b);
            }
        } else if (k == B_PLAY) {
            int on = !wm_dsp_demo_running();
            wm_dsp_demo_toggle(on);
            app_say("DEMO", on ? "PLAY" : "STOP");
        } else if (k == B_ARP) {
            wm_preset_t tmp = edit_p;
            edit_p = saved_copy;
            saved_copy = tmp;
            comparing = (uint8_t)!comparing;
            wm_dsp_set_preset(&edit_p);
            app_say("COMPARE", comparing ? "ORIG" : "EDIT");
        } else if (k == B_SEQ) {
            uint32_t next = (set.slot < WM_NFACTORY)
                          ? (WM_NFACTORY + (set.slot % WM_NUSER))
                          : ((set.slot - WM_NFACTORY) % WM_NFACTORY);
            char tag[6];
            load_slot(next);
            s_slot_tag(next, tag);
            app_say(next < WM_NFACTORY ? "PRESET" : "USER", tag);
        } else if (k == B_SAVE) {
            if (!save_mode) {
                save_mode = 1u;
                save_slot = (set.slot >= WM_NFACTORY) ? (uint8_t)(set.slot - WM_NFACTORY) : 0u;
                save_name_idx = 0u;
                ui.msg_until = 0u;
                ui.redraw = 1u;
            } else {
                save_confirm_write();
            }
        } else if (k == B_REC && FM1B_BLE) {
            ui.rec_t = plat_ms();
        }
    }

    if (FM1B_BLE && ui.rec_t) {
        if ((btn >> B_REC) & 1u) {
            if (plat_ms() - ui.rec_t >= 1000u) {
                ui.rec_t = 0u;
                set.ble_off = (uint8_t)!set.ble_off;
                plat_ble_enable(!set.ble_off);
                plat_store_save(OBJ_SETTINGS, &set, sizeof set);
                app_say("BLUETOOTH", set.ble_off ? "OFF" : "ON");
            }
        } else {
            ui.rec_t = 0u;
            wm_dsp_all_notes_off();
            app_say("VOICES", "MUTED");
        }
    }

    if ((e = plat_enc(EN_PRESET)) != 0) {
        if (save_mode) {
            int32_t s = (int32_t)save_slot + e;
            while (s < 0) s += (int32_t)WM_NUSER;
            while (s >= (int32_t)WM_NUSER) s -= (int32_t)WM_NUSER;
            save_slot = (uint8_t)s;
            ui.redraw = 1u;
        } else {
            int32_t idx = (int32_t)set.slot + e;
            while (idx < 0) idx += (int32_t)WM_TOTAL_SLOTS;
            while (idx >= (int32_t)WM_TOTAL_SLOTS) idx -= (int32_t)WM_TOTAL_SLOTS;
            load_slot((uint32_t)idx);
            {
                char tag[6];
                s_slot_tag((uint32_t)idx, tag);
                app_say(tag, edit_p.name);
            }
        }
    }

    if ((e = plat_enc(EN_SELECT)) != 0) {
        if (!save_mode) {
            int32_t pg = (int32_t)ui.page + e;
            while (pg < 0) pg += PG_COUNT;
            while (pg >= PG_COUNT) pg -= PG_COUNT;
            ui.page = (uint8_t)pg;
            ui.msg_until = 0u;
            ui.redraw = 1u;
        }
    }

    /* ALGO encoder = Instant Buchla 292 LPG Mode switch (BOTH / LPF / VCA) from any screen! */
    if ((e = plat_enc(EN_ALGO)) != 0) {
        if (!save_mode) {
            int32_t v = adj_u8(&edit_p.lpg_mode, e, 0, (int32_t)WM_NLPG - 1);
            apply_edit("LPG 292", LPG_STR[v]);
        }
    }

    for (k = 0; k < 4u; k++) {
        if ((e = plat_enc((int)(EN_K1 + k))) != 0) turn_knob(k, e);
    }

    if (keys != ui.keys || btn != ui.btn) ui.redraw = 1u;
    ui.keys = keys;
    ui.btn = btn;

    {
        uint32_t bleds = 0u;
        if (ui.page == PG_HOME) bleds |= 1u << B_HOME;
        else if (ui.page == PG_FOLD || ui.page == PG_FM) bleds |= 1u << B_EDIT;
        else if (ui.page == PG_LPG  || ui.page == PG_UNC) bleds |= 1u << B_SEL;
        else if (ui.page == PG_ENV1 || ui.page == PG_ENV2) bleds |= 1u << B_ENV;
        else if (ui.page == PG_FX1  || ui.page == PG_FX2)  bleds |= 1u << B_FX;
        else if (ui.page == PG_LFO) bleds |= 1u << B_LFO;
        else if (ui.page == PG_GLO) bleds |= 1u << B_GLO;
        if (dirty || save_mode) bleds |= 1u << B_SAVE;
        if (comparing) bleds |= 1u << B_ARP;
        if (set.slot >= WM_NFACTORY) bleds |= 1u << B_SEQ;
        if (wm_dsp_demo_running()) bleds |= 1u << B_PLAY;
        plat_play_red(0);
        plat_glow(1);
        plat_leds(bleds | btn, keys);
    }
}

void app_input_only(void) { input(); }

/* ----------------------------------------------------------- UI drawing --- */

/* 1970s Buchla Banana-Jack Module Card */
static void draw_card(int32_t x, int32_t y, int32_t w, int32_t h,
                      const char *ktag, const char *label, const char *val,
                      int32_t pct, int lit, uint16_t accent)
{
    uint16_t bg = lit ? WM_CARD_HI : WM_CARD;
    uint16_t br = lit ? accent : WM_BORDER;
    int32_t bw = w - 10;
    int32_t fill = (clamp(pct, 0, 100) * bw) / 100;
    int compact = (w < 80);

    cv_rect(x, y, w, h, br);
    cv_rect(x + 1, y + 1, w - 2, h - 2, bg);
    cv_rect(x + 1, y + 1, w - 2, compact ? 14 : 15, lit ? accent : WM_HDR);
    /* Signature Buchla banana-jack colored socket dot on top-left of every card! */
    if (!lit) {
        cv_rect(x + 3, y + 4, 4, 6, accent);
    }

    if (compact) {
        cv_text(x + 9, y + 2, &FONT_T, ktag, lit ? C_BLACK : accent);
        cv_text(x + 19, y + 2, &FONT_T, label, lit ? C_BLACK : WM_WHITE);
        cv_text(x + (w - text_w(&FONT_B, val)) / 2, y + 21, &FONT_B, val, WM_WHITE);
    } else {
        cv_text(x + 9, y + 2, &FONT_XS, ktag, lit ? C_BLACK : accent);
        cv_text(x + 28, y + 2, &FONT_XS, label, lit ? C_BLACK : WM_WHITE);
        cv_text(x + (w - text_w(&FONT_B, val)) / 2, y + 21, &FONT_B, val, WM_WHITE);
    }

    cv_rect(x + 5, y + h - 8, bw, 4, WM_DEEP);
    if (fill > 0) cv_rect(x + 5, y + h - 8, fill, 4, accent);
}

/* Live Buchla 259 Wavefolder Oscilloscope + 292 CdS Vactrol Lamp + 6 Voice LEDs */
static void draw_scope(int32_t x, int32_t y, int32_t w, int32_t h, const wm_meter_t *m, int full)
{
    int32_t i, n_pts = 56;
    int32_t top_y = full ? (y + 16) : (y + 3);
    int32_t bot_y = y + h - 3;
    int32_t mid_y = (top_y + bot_y) / 2;
    int32_t amp = (bot_y - top_y) / 2 - 2;
    int32_t px = x + 4, py = mid_y;
    uint16_t trace_col = (m->live_vact > 0.25f) ? WM_CYAN : WM_BLUE;

    /* Machined silver border + dark Buchla lab CRT */
    cv_rect(x, y, w, h, WM_SILVER);
    cv_rect(x + 1, y + 1, w - 2, h - 2, WM_DEEP);

    /* Subtle CRT graticule */
    cv_rect(x + 4, mid_y, w - 8, 1, WM_GRID);
    cv_rect(x + w / 2, top_y, 1, bot_y - top_y, WM_GRID);
    if (full) {
        cv_rect(x + 4, top_y - 1, w - 8, 1, WM_GRID);
        cv_rect(x + w / 4, top_y, 1, bot_y - top_y, WM_GRID);
        cv_rect(x + (3 * w) / 4, top_y, 1, bot_y - top_y, WM_GRID);
    }

    /* Draw live folded Buchla 259 waveform (2 cycles!) */
    for (i = 0; i <= n_pts; i++) {
        float ph = (float)i * (2.0f / (float)n_pts);
        float sv = wm_eval_scope(&edit_p, m, ph);
        int32_t nx = x + 4 + (i * (w - 8)) / n_pts;
        int32_t ny = mid_y - (int32_t)(sv * (float)amp);
        if (ny < top_y) ny = top_y;
        if (ny > bot_y) ny = bot_y;
        if (i > 0) {
            cv_line(px, py, nx, ny, trace_col);
            if (full) cv_line(px, py - 1, nx, ny - 1, WM_WHITE);
        }
        px = nx;
        py = ny;
    }

    if (full) {
        /* Top CRT bar: 259 / 292 mode badges + glowing Vactrol CdS lamp + 6 voice LEDs */
        cv_text(x + 5, y + 3, &FONT_T, "259 FOLD", WM_RED);
        cv_text(x + 62, y + 3, &FONT_T, "292:", WM_MUTED);
        cv_text(x + 86, y + 3, &FONT_T, LPG_STR[edit_p.lpg_mode], WM_YELLOW);

        /* Vactrol CdS optocoupler glow indicator */
        {
            int32_t vw = (int32_t)(m->live_vact * 28.0f);
            cv_rect(x + 124, y + 5, 30, 6, RGB(40, 34, 18));
            if (vw > 0) cv_rect(x + 125, y + 6, vw, 4, WM_YELLOW);
        }

        /* 6 Buchla voice LEDs (top-right) */
        for (i = 0; i < (int32_t)WM_VOICES; i++) {
            int32_t lx = x + w - 58 + i * 9;
            int on = (m->voice_lvl[i] > 6u);
            cv_rect(lx, y + 4, 6, 7, on ? WM_RED : RGB(54, 26, 26));
            if (on) cv_rect(lx + 2, y + 6, 2, 2, WM_YELLOW);
        }
    }
}

static void draw(void)
{
    wm_meter_t m;
    uint32_t i, now = plat_ms();
    char b0[16], b1[16], b2[16], b3[16];
    char tag[6];
    int lit[4];

    wm_dsp_get_meter(&m);
    for (i = 0; i < 4u; i++)
        lit[i] = (ui.turned_at[i] && now - ui.turned_at[i] < 450u) ? 1 : 0;

    /* ===== TOP 1970s BUCHLA 200 ANODIZED HEADER (240 x 52) ===== */
    cv_begin(240, 52, WM_BG);
    cv_text(6, 2, &FONT_XS, "WestMaestro", WM_SILVER);
    cv_text(88, 3, &FONT_T, "259/292", WM_YELLOW);
    if (wm_dsp_demo_running())
        cv_text(138, 3, &FONT_T, "DEMO", WM_EMERALD);
    else if (comparing)
        cv_text(138, 3, &FONT_T, "CMP", WM_YELLOW);
    else if (FM1B_BLE)
        cv_text(138, 3, &FONT_T, "BLE", plat_ble_connected() ? WM_CYAN : WM_DIM);

    {
        const char *pt = save_mode ? "SAVE" : PG_NAME[ui.page];
        int32_t pw = text_w(&FONT_T, pt) + 8;
        uint16_t pc = save_mode ? WM_RED
                    : (ui.page == PG_HOME) ? WM_SILVER
                    : (ui.page == PG_FOLD) ? WM_RED
                    : (ui.page == PG_FM)   ? WM_BLUE
                    : (ui.page == PG_LPG || ui.page == PG_UNC) ? WM_YELLOW
                    : (ui.page == PG_FX1 || ui.page == PG_FX2) ? WM_VIOLET : WM_WHITE;
        cv_rect(234 - pw, 2, pw, 13, pc);
        cv_text(234 - pw + 4, 3, &FONT_T, pt, C_BLACK);
    }

    /* Buchla 4-color banana-jack accent stripe under title! */
    cv_rect(4,   17, 58, 2, WM_RED);
    cv_rect(62,  17, 58, 2, WM_BLUE);
    cv_rect(120, 17, 58, 2, WM_YELLOW);
    cv_rect(178, 17, 58, 2, WM_VIOLET);

    /* Preset Readout Bar (y=21..49) */
    cv_rect(4, 21, 232, 28, WM_BORDER);
    cv_rect(5, 22, 230, 26, WM_CARD);
    if (now < ui.msg_until) {
        int32_t x = cv_text(10, 27, &FONT_B, ui.msg[0], WM_YELLOW);
        cv_text(x + 8, 27, &FONT_B, ui.msg[1], WM_WHITE);
    } else {
        uint16_t bcol = (set.slot < WM_NFACTORY) ? WM_RED : WM_EMERALD;
        s_slot_tag(set.slot, tag);
        cv_rect(8, 25, 35, 20, bcol);
        cv_text(8 + (35 - text_w(&FONT_XS, tag)) / 2, 27, &FONT_XS, tag,
                (set.slot < WM_NFACTORY) ? WM_WHITE : C_BLACK);
        {
            int32_t x = cv_text(49, 27, &FONT_B, edit_p.name, WM_WHITE);
            if (dirty) cv_text(x + 3, 27, &FONT_B, "*", WM_YELLOW);
        }
        {
            const char *ct = (set.slot >= WM_NFACTORY) ? "USER" : CAT_STR[edit_p.cat];
            uint16_t cc = (set.slot >= WM_NFACTORY) ? WM_EMERALD
                        : (edit_p.cat == WM_CAT_PLUCK) ? WM_YELLOW
                        : (edit_p.cat == WM_CAT_PAD)   ? WM_VIOLET
                        : (edit_p.cat == WM_CAT_KEYS)  ? WM_BLUE : WM_RED;
            int32_t cw = text_w(&FONT_T, ct) + 8;
            cv_rect(232 - cw, 28, cw, 13, WM_DEEP);
            cv_text(232 - cw + 4, 29, &FONT_T, ct, cc);
        }
    }
    cv_blit(0, 0);

    /* ===== MAIN WORKSPACE (240 x 134, y=52) ===== */
    cv_begin(240, 134, WM_BG);

    if (save_mode) {
        char utag[6];
        s_slot_tag(WM_NFACTORY + save_slot, utag);
        cv_rect(8, 4, 224, 126, WM_SILVER);
        cv_rect(9, 5, 222, 124, WM_CARD);
        cv_text(18, 12, &FONT_B, "STORE WEST PATCH", WM_YELLOW);
        cv_text(18, 35, &FONT_XS, "USER SLOT (PRESET):", WM_MUTED);
        cv_rect(18, 50, 46, 22, WM_EMERALD);
        cv_text(27, 54, &FONT_B, utag, C_BLACK);
        cv_text(72, 54, &FONT_B, user_ptr(save_slot)->name, WM_WHITE);
        cv_text(18, 80, &FONT_XS, "NAME (K1):", WM_MUTED);
        cv_text(88, 80, &FONT_XS, save_name_idx == 0u ? edit_p.name : USER_NAMES[save_name_idx], WM_CYAN);
        cv_rect(18, 102, 204, 21, WM_RED);
        cv_text(18 + (204 - text_w(&FONT_XS, "PRESS SAVE TO STORE")) / 2, 106,
                &FONT_XS, "PRESS SAVE TO STORE", WM_WHITE);
    } else if (ui.page == PG_HOME) {
        draw_scope(6, 2, 228, 67, &m, 1);
        s_int(edit_p.fold, b0);
        s_int(edit_p.fm_idx, b1);
        s_int(edit_p.lpg_dec, b2);
        s_int(edit_p.rev_mix, b3);
        draw_card(6,   73, 54, 57, "1", "FLD", b0, edit_p.fold,    lit[0], WM_RED);
        draw_card(64,  73, 54, 57, "2", "FM",  b1, edit_p.fm_idx,  lit[1], WM_BLUE);
        draw_card(122, 73, 54, 57, "3", "LPG", b2, edit_p.lpg_dec, lit[2], WM_YELLOW);
        draw_card(180, 73, 54, 57, "4", "REV", b3, edit_p.rev_mix, lit[3], WM_VIOLET);
    } else if (ui.page == PG_FOLD) {
        draw_scope(6, 2, 228, 28, &m, 0);
        s_int(edit_p.fold, b0);
        s_signed(edit_p.sym, b1);
        s_int(edit_p.fold_env, b2);
        s_int(edit_p.sub_lvl, b3);
        draw_card(6,   34, 112, 47, "K1", "WAVEFOLD", b0, edit_p.fold,     lit[0], WM_RED);
        draw_card(122, 34, 112, 47, "K2", "SYMMETRY", b1, (int32_t)edit_p.sym + 50, lit[1], WM_RED);
        draw_card(6,   85, 112, 47, "K3", "FOLD ENV", b2, edit_p.fold_env, lit[2], WM_YELLOW);
        draw_card(122, 85, 112, 47, "K4", "SUB OCT",  b3, edit_p.sub_lvl,  lit[3], WM_BLUE);
    } else if (ui.page == PG_FM) {
        draw_scope(6, 2, 228, 28, &m, 0);
        s_int(edit_p.fm_idx, b0);
        s_int(edit_p.ring_mod, b3);
        draw_card(6,   34, 112, 47, "K1", "FM INDEX", b0, edit_p.fm_idx,   lit[0], WM_BLUE);
        draw_card(122, 34, 112, 47, "K2", "FM RATIO", RATIO_STR[edit_p.fm_ratio], (int32_t)edit_p.fm_ratio * 100 / 15, lit[1], WM_BLUE);
        draw_card(6,   85, 112, 47, "K3", "MOD WAVE", MODW_STR[edit_p.mod_wave], (int32_t)edit_p.mod_wave * 33, lit[2], WM_CYAN);
        draw_card(122, 85, 112, 47, "K4", "RING MOD", b3, edit_p.ring_mod, lit[3], WM_RED);
    } else if (ui.page == PG_LPG) {
        s_int(edit_p.lpg_dec, b1); s_int(edit_p.vact_ring, b2); s_int(edit_p.lpg_reso, b3);
        draw_card(6,   6, 112, 58, "K1", "LPG MODE", LPG_STR[edit_p.lpg_mode], (int32_t)edit_p.lpg_mode * 50, lit[0], WM_YELLOW);
        draw_card(122, 6, 112, 58, "K2", "LPG DEC",  b1, edit_p.lpg_dec,   lit[1], WM_YELLOW);
        draw_card(6,  69, 112, 58, "K3", "VACT RNG", b2, edit_p.vact_ring, lit[2], WM_RED);
        draw_card(122,69, 112, 58, "K4", "LPG RESO", b3, edit_p.lpg_reso,  lit[3], WM_BLUE);
    } else if (ui.page == PG_UNC) {
        s_int(edit_p.lpg_offs, b0); s_int(edit_p.uncert, b1);
        s_int(edit_p.vel_sens, b2); s_int(edit_p.spread, b3);
        draw_card(6,   6, 112, 58, "K1", "LPG OFFS", b0, edit_p.lpg_offs, lit[0], WM_YELLOW);
        draw_card(122, 6, 112, 58, "K2", "UNCERT",   b1, edit_p.uncert,   lit[1], WM_VIOLET);
        draw_card(6,  69, 112, 58, "K3", "VEL SENS", b2, edit_p.vel_sens, lit[2], WM_RED);
        draw_card(122,69, 112, 58, "K4", "SPREAD",   b3, edit_p.spread,   lit[3], WM_CYAN);
    } else if (ui.page == PG_ENV1) {
        s_int(edit_p.amp_atk, b0); s_int(edit_p.amp_dec, b1);
        s_int(edit_p.amp_sus, b2); s_int(edit_p.amp_rel, b3);
        draw_card(6,   6, 112, 58, "K1", "AMP ATK",  b0, edit_p.amp_atk, lit[0], WM_SILVER);
        draw_card(122, 6, 112, 58, "K2", "AMP DEC",  b1, edit_p.amp_dec, lit[1], WM_SILVER);
        draw_card(6,  69, 112, 58, "K3", "AMP SUS",  b2, edit_p.amp_sus, lit[2], WM_YELLOW);
        draw_card(122,69, 112, 58, "K4", "AMP REL",  b3, edit_p.amp_rel, lit[3], WM_YELLOW);
    } else if (ui.page == PG_ENV2) {
        s_int(edit_p.timb_atk, b0); s_int(edit_p.timb_dec, b1); s_int(edit_p.timb_sus, b2);
        draw_card(6,   6, 112, 58, "K1", "TIMB ATK", b0, edit_p.timb_atk, lit[0], WM_RED);
        draw_card(122, 6, 112, 58, "K2", "TIMB DEC", b1, edit_p.timb_dec, lit[1], WM_RED);
        draw_card(6,  69, 112, 58, "K3", "TIMB SUS", b2, edit_p.timb_sus, lit[2], WM_BLUE);
        draw_card(122,69, 112, 58, "K4", "281 MODE", STRK_STR[edit_p.strike_mode], edit_p.strike_mode ? 100 : 15, lit[3], WM_YELLOW);
    } else if (ui.page == PG_FX1) {
        s_int(edit_p.rev_mix, b1); s_int(edit_p.rev_size, b2);
        draw_card(6,   6, 112, 58, "K1", "REVERB",   REV_STR[edit_p.rev_mode], (int32_t)edit_p.rev_mode * 33, lit[0], WM_VIOLET);
        draw_card(122, 6, 112, 58, "K2", "REV MIX",  b1, edit_p.rev_mix,  lit[1], WM_VIOLET);
        draw_card(6,  69, 112, 58, "K3", "REV SIZE", b2, edit_p.rev_size, lit[2], WM_BLUE);
        draw_card(122,69, 112, 58, "K4", "CHORUS",   CHR_STR[edit_p.chr_mode], (int32_t)edit_p.chr_mode * 33, lit[3], WM_CYAN);
    } else if (ui.page == PG_FX2) {
        s_int(edit_p.dly_mix, b0);
        s_int(55 + ((int32_t)edit_p.dly_time * 303) / 100, b1); s_cat(b1, "ms");
        s_int(edit_p.glide, b3);
        draw_card(6,   6, 112, 58, "K1", "BBD DLY",  b0, edit_p.dly_mix,  lit[0], WM_VIOLET);
        draw_card(122, 6, 112, 58, "K2", "DLY TIME", b1, edit_p.dly_time, lit[1], WM_BLUE);
        draw_card(6,  69, 112, 58, "K3", "VOICE",    VMODE_STR[edit_p.voice_mode], (int32_t)edit_p.voice_mode * 50, lit[2], WM_YELLOW);
        draw_card(122,69, 112, 58, "K4", "GLIDE",    b3, edit_p.glide,    lit[3], WM_EMERALD);
    } else if (ui.page == PG_LFO) {
        s_int(edit_p.lfo_rate, b0); s_int(edit_p.fold_lfo, b1);
        s_int(edit_p.vib_depth, b2); s_int(edit_p.uncert, b3);
        draw_card(6,   6, 112, 58, "K1", "LFO RATE", b0, edit_p.lfo_rate,  lit[0], WM_BLUE);
        draw_card(122, 6, 112, 58, "K2", "FOLD LFO", b1, edit_p.fold_lfo,  lit[1], WM_RED);
        draw_card(6,  69, 112, 58, "K3", "VIB DPTH", b2, edit_p.vib_depth, lit[2], WM_YELLOW);
        draw_card(122,69, 112, 58, "K4", "UNCERT",   b3, edit_p.uncert,    lit[3], WM_VIOLET);
    } else {
        if (set.midi_ch == 0u) s_copy(b0, "OMNI", 8u); else s_int(set.midi_ch, b0);
        s_int(set.bend_range, b2); s_cat(b2, " ST");
        draw_card(6,   6, 112, 58, "K1", "MIDI CH",  b0, (int32_t)set.midi_ch * 6, lit[0], WM_SILVER);
        draw_card(122, 6, 112, 58, "K2", "VEL CRV",  VCURVE_STR[set.vel_curve], (int32_t)set.vel_curve * 50, lit[1], WM_YELLOW);
        draw_card(6,  69, 112, 58, "K3", "BEND RNG", b2, (int32_t)set.bend_range * 8, lit[2], WM_BLUE);
        draw_card(122,69, 112, 58, "K4", "PRESSURE", PRS_STR[set.prs_dest], (int32_t)set.prs_dest * 33, lit[3], WM_RED);
    }
    cv_blit(0, 52);

    /* ===== BOTTOM BUCHLA TAB BAR + KEYBOARD + TELEMETRY (240 x 54, y=186) ===== */
    cv_begin(240, 54, WM_BG);
    cv_rect(0, 0, 240, 1, WM_BORDER);
    {
        static const char *const TABS[5] = { "HOME", "EDIT:259", "SEL:292", "ENV:281", "FX:SPRG" };
        static const uint16_t TCOL[5]    = { WM_SILVER, WM_RED, WM_YELLOW, WM_BLUE, WM_VIOLET };
        int active_tab = (ui.page == PG_HOME) ? 0
                       : (ui.page == PG_FOLD || ui.page == PG_FM) ? 1
                       : (ui.page == PG_LPG  || ui.page == PG_UNC) ? 2
                       : (ui.page == PG_ENV1 || ui.page == PG_ENV2) ? 3
                       : (ui.page == PG_FX1  || ui.page == PG_FX2)  ? 4 : -1;
        for (i = 0; i < 5u; i++) {
            int32_t tx = 4 + (int32_t)i * 47;
            int on = ((int)i == active_tab);
            cv_rect(tx, 3, 44, 16, on ? TCOL[i] : WM_CARD);
            cv_rect(tx, 3, 44, 2,  TCOL[i]);
            cv_text(tx + (44 - text_w(&FONT_T, TABS[i])) / 2, 6, &FONT_T, TABS[i],
                    on ? (i == 1u ? WM_WHITE : C_BLACK) : WM_WHITE);
        }
    }

    /* 27-key touchplate visualizer */
    {
        static const uint8_t WK[16] = PLAT_WHITE_KEYS;
        static const uint8_t BK[11] = PLAT_BLACK_KEYS;
        static const uint8_t AT[11] = { 0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14 };
        for (i = 0; i < 16u; i++) {
            int on = (ui.keys >> WK[i]) & 1u;
            cv_rect(8 + (int32_t)i * 14, 27, 12, 9, on ? WM_YELLOW : RGB(58, 64, 78));
        }
        for (i = 0; i < 11u; i++) {
            int on = (ui.keys >> BK[i]) & 1u;
            cv_rect(8 + (int32_t)AT[i] * 14 + 8, 22, 10, 6, on ? WM_RED : RGB(32, 36, 46));
        }
    }

    cv_text(6, 40, &FONT_XS, "OCT", WM_MUTED);
    s_signed(set.octave, b0);
    cv_text(30, 40, &FONT_XS, b0, WM_SILVER);

    cv_text(58, 40, &FONT_XS, VMODE_STR[edit_p.voice_mode], WM_CYAN);

    cv_text(116, 40, &FONT_XS, "CPU", WM_MUTED);
    s_int((int32_t)ui.cpu_pct, b1); s_cat(b1, "%");
    cv_text(140, 40, &FONT_XS, b1, ui.cpu_pct > 75u ? WM_RED : WM_EMERALD);

    cv_text(178, 40, &FONT_XS, "VOL", WM_MUTED);
    s_int((int32_t)(plat_master() * 100u / 4096u), b2); s_cat(b2, "%");
    cv_text(204, 40, &FONT_XS, b2, WM_WHITE);
    cv_blit(0, 186);
}

void app_ui_init(void)
{
    touch_on(1);
    lcd_fill(0, 0, 240, 240, WM_BG);
    ui.redraw = 1u;
}

void app_frame(void)
{
    static uint32_t last_pct, last_ble, last_midi, last_anim_t;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    uint32_t ble_st = (uint32_t)plat_ble_connected();

    input();
    speak();

    for (i = 0; i < 4u; i++) {
        if (ui.turned_at[i] && now - ui.turned_at[i] >= 450u) {
            ui.turned_at[i] = 0u;
            ui.redraw = 1u;
        }
    }

    if (now - last_anim_t >= 66u) {
        last_anim_t = now;
        ui.cpu_pct = plat_cpu_pct();
        if (ui.page <= PG_FM || wm_dsp_demo_running())
            ui.redraw = 1u;
    }

    if (midi_rx_cnt != last_midi || pct != last_pct || ble_st != last_ble
        || (ui.msg_until && now >= ui.msg_until)) {
        last_midi = midi_rx_cnt;
        last_pct = pct;
        last_ble = ble_st;
        if (now >= ui.msg_until) ui.msg_until = 0u;
        ui.redraw = 1u;
    }

    if (ui.redraw) {
        ui.redraw = 0u;
        draw();
    }
}

int app_file_busy(void) { return wm_dsp_demo_running(); }

void app_file_changed(uint32_t obj)
{
    if (obj == OBJ_SETTINGS || obj == OBJ_USER_A || obj == OBJ_USER_B) {
        store_load_all();
        wm_dsp_set_global(set.bend_range, set.vel_curve, set.prs_dest);
        load_slot(set.slot);
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    wm_meter_t m;
    wm_dsp_get_meter(&m);
    if (!strcmp(what, "slot"))          *got = (int)set.slot;
    else if (!strcmp(what, "page"))     *got = (int)ui.page;
    else if (!strcmp(what, "voices"))   *got = (int)m.active_count;
    else if (!strcmp(what, "fold"))     *got = (int)edit_p.fold;
    else if (!strcmp(what, "fm_idx"))   *got = (int)edit_p.fm_idx;
    else if (!strcmp(what, "lpg_mode")) *got = (int)edit_p.lpg_mode;
    else if (!strcmp(what, "lpg_dec"))  *got = (int)edit_p.lpg_dec;
    else if (!strcmp(what, "dirty"))    *got = (int)dirty;
    else if (!strcmp(what, "demo"))     *got = wm_dsp_demo_running();
    else if (!strcmp(what, "savemode")) *got = (int)save_mode;
    else return 0;
    return 1;
}
#endif
