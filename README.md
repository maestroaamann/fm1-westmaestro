# WestMaestro — West-Coast Buchla 259 Wavefolder + 292 Vactrol LPG Polysynth for M-VAVE FM-1

![WestMaestro Home Screen](docs/img/screen-home.png)

**WestMaestro** brings classic 1970s **West-Coast synthesis** — inspired by the **Buchla 259 Complex Oscillator**, **292 Vactrol Low-Pass Gate (LPG)**, **281 Dual Function Generator**, and **266 Source of Uncertainty** — to the **M-VAVE FM-1** pocket synthesizer, complete with a **live 259 wavefolder oscilloscope**, glowing **CdS vactrol optocoupler meter**, and **48 musical West-Coast presets** (`P00`–`P47`) + **64 saveable user slots** (`U00`–`U63`).

## Highlights

- **Buchla 259 Complex Oscillator & 5-Stage Sinusoidal Wavefolder**:
  - Pure sine-core principal oscillator driven through a smooth **5-stage wavefolder** (`WAVEFOLD 0..100`) with **Symmetry Bias** (`-50..+50`) for warm even harmonics + pure `-1` octave sub-sine.
  - Dedicated **Modulation Oscillator** with **16 harmonic & West-Coast metallic/woody ratios** (`0.50x` to `7.00x`, including `1.41x`, `2.41x`, `2.76x`, `5.40x`), **4 waveforms** (`SINE`, `TRI`, `SAW`, `PULSE`), **Through-Zero Linear FM**, and **Ring Modulation**.
- **Buchla 292 Dual-Stage Vactrol Low-Pass Gate (LPG)**:
  - **3 Classic Modes** (instantly switchable from any page via the `ALGO` knob!):
    - **`BOTH`** — Authentic Combo LPG where the vactrol sweeps cutoff and amplitude together for unmistakable organic woody plucks, bongos, marimbas, and pings.
    - **`LPF`** — Warm 12 dB/oct vactrol low-pass filter for lush evolving West-Coast pads and liquid leads.
    - **`VCA`** — Pure vactrol amplitude gate preserving full shimmering wavefolder & bell overtones.
  - Realistic **two-stage CdS optocoupler physics** (`LPG DEC` + `VACT RNG` lingering tail glow) + **`281 MODE`** (`PLUCK` transient strike or `GATE` sustained ASR).
- **Buchla 266 Source of Uncertainty & Feedback-Free Studio FX**:
  - Smooth fluctuating random voltage (`UNCERT`) gently animating wavefold, FM, and micro-pitch.
  - **4-Mode Reverb** (`OFF`, `SPRING`, `ROOM`, `HALL`) built with exact unity-gain Schroeder allpasses (zero feedback/runaway), **4-Mode Stereo Chorus** (`OFF`, `STUDIO`, `DIMEN`, `ENSEM`), and **Analog Stereo BBD Delay**.
- **112 Total Presets (48 Factory + 64 Saveable User Slots)**:
  - `P00–P11` **LPG Plucks, Bongos, Marimbas & Bells**: `BUCHLA BONG`, `VACTROL MAR`, `WOOD KALIMB`, `LIQUID PLCK`, `SERGE BELL`, `BAMBOO PING`, `GLASS KOTO`, `ORGANIC HRP`, `STEEL DRUM`, `HOLLOW TINE`, `MALLET FOLD`, `WARM ZITHER`
  - `P12–P23` **Evolving West-Coast Pads & Swells**: `BERKELEY PD`, `FOLD DRIFT`, `VELVET LPG`, `GLASS CLOUD`, `ANALOG MIST`, `GOLDEN SINE`, `SOLAR HARP`, `MORNING 259`, `UNCERTAIN P`, `DREAM FOLD`, `TIDE SWELL`, `WARM CHOIR`
  - `P24–P35` **Complex Keys, Folding EPs & Chimes**: `WEST COAST`, `FOLDING EP`, `TUBE CHIMES`, `SILVER BELL`, `FM CLAVINET`, `CRYSTAL KEY`, `BRONZE GONG`, `WARM ORGAN`, `HARMONIC EP`, `CELESTA 259`, `SYMMETRY KY`, `HOLLOW REED`
  - `P36–P47` **Rubber Basses, Liquid Leads, Mono & Init**: `BUCHLA BASS`, `RUBBER SUB`, `FOLDING BSS`, `ACID FOLDER`, `LIQUID LEAD`, `SERGE LEAD`, `TZ-FM SOLO`, `WOODY FLUTE`, `SOFT HORNS`, `SYNC FOLDER`, `WEST GLIDE`, `INIT 259`

## Screens & Controls

| Home (259 Wavefolder Scope) | Wavefolder (259) | Vactrol LPG (292) | Store Patch |
| :---: | :---: | :---: | :---: |
| ![Home](docs/img/screen-home.png) | ![Fold](docs/img/screen-fold.png) | ![LPG](docs/img/screen-lpg.png) | ![Save](docs/img/screen-save.png) |

| Control | Function |
| :--- | :--- |
| **`HOME` Knobs 1–4** | **`1 FLD`** (Wavefold), **`2 FM`** (TZ-FM Index), **`3 LPG`** (Vactrol Decay), **`4 REV`** (Spring/Hall Mix) |
| **`PRESET` knob** | Browse all 112 patches (`P00–P47` + `U00–U63`) |
| **`ALGO` knob** | Instantly switch **Buchla 292 LPG Mode (`BOTH` / `LPF` / `VCA`)** from any screen |
| **`EDIT`** | Toggle **`WAVEFOLD`** (`FOLD`, `SYMMETRY`, `FOLD ENV`, `SUB OCT`) ↔ **`COMPLEX`** (`FM INDEX`, `FM RATIO`, `MOD WAVE`, `RING MOD`) |
| **`SEL`** | Toggle **`LPG 292`** (`LPG MODE`, `LPG DEC`, `VACT RNG`, `LPG RESO`) ↔ **`UNCERT`** (`LPG OFFS`, `UNCERT`, `VEL SENS`, `SPREAD`) |
| **`ENV`** | Toggle **`281 AMP`** (`ATK`, `DEC`, `SUS`, `REL`) ↔ **`281 TIMB`** (`TIMB ATK`, `TIMB DEC`, `TIMB SUS`, `281 MODE` `GATE`/`PLUCK`) |
| **`FX`** | Toggle **`FX 1/2`** (`REVERB`, `REV MIX`, `REV SIZE`, `CHORUS`) ↔ **`FX 2/2`** (`BBD DLY`, `DLY TIME`, `VOICE`, `GLIDE`) |
| **`LFO` / `GLO`** | Modulation (`LFO RATE`, `FOLD LFO`, `VIB DPTH`, `UNCERT`) and Global (`MIDI CH`, `VEL CRV`, `BEND RNG`, `PRESSURE`) |
| **`SEQ` / `ARP` / `PLAY` / `SAVE`** | Factory↔User bank flip, A/B Compare, West-Coast demo, Save to `U00–U63` |

### MIDI CC Map
- **CC 1**: Mod Wheel (Wavefold + Vibrato) · **CC 64**: Sustain · **CC 70**: Wavefold · **CC 71**: TZ-FM Index · **CC 72**: LPG Decay · **CC 73**: Vactrol Ring · **CC 74**: LPG Offset · **CC 91**: Reverb Mix · **Program Change (`0–111`)**: `P00–P47` (`0–47`) & `U00–U63` (`48–111`) · **Polyphonic & Channel Aftertouch**: Routable to `FOLD`, `LPG`, or `BOTH`.

## Installation

1. **Back up your FM-1 first** using **M-Flasher** (full 2 MB flash backup).
2. Download the verified `.fwsc` package from [Releases](https://github.com/maestroaamann/fm1-westmaestro/releases/latest) (or `firmware/` in this repo):
   - **`westmaestro-1.0.0.fwsc`** — Full build with Bluetooth MIDI + USB-MIDI + USB Audio (**recommended**)
   - **`westmaestro-usb-1.0.0.fwsc`** — USB-only build (no BLE stack)
3. Flash via **M-Flasher** (hold **`REC`** while powering on if you ever need recovery mode).

## Building from Source

Built on [fm1-base](https://github.com/charlesvestal/fm1-base) (JieLi AC791N / `pi32v2`):

```bash
./build.sh --release 1.0.0
```

## License

MPL-2.0
