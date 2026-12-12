# Vocal Chain

![Vocal Chain](screenshot.png)

A full vocal channel strip (AU / VST3) in one window, aimed at the Amy Winehouse / Jeff Buckley kind of vocal: warm, pushed, glued, with slapback and plate. Every module has its own power lamp and can be switched in or out (with a short crossfade, so no clicks).

Not affiliated with any hardware maker; the descriptions below only say what each module is modelled on.

## Signal chain

| # | Module | Modelled on | Controls |
|---|--------|-------------|----------|
| 1 | **Preamp 73** | Class-A transistor mic pre (1073-style) | Gain (0 to +30 dB in 5 dB steps), High Pass (off/50/80/160/300 Hz, 18 dB/oct), Output |
| 2 | **Program EQ** | Passive tube program EQ (EQP-1A style) + companion mid-dip unit | Low Boost / CPS (20/30/60/100) / Low Atten, KCS (3-16k) / High Boost / Bandwidth, Atten Sel (5/10/20k) / High Atten, Dip Freq / Dip |
| 3 | **FET 76** | FET limiting amplifier (1176-style) | Input, Output, Attack 1-7, Release 1-7 (7 = fastest, like the original), Ratio 4/8/12/20/All-buttons, GR meter |
| 4 | **Opto 2A** | Tube opto leveling amp (LA-2A-style), T4 cell with two-stage, memory-dependent release | Gain, Peak Reduction, Compress/Limit, VU meter (GR/+4/+10) |
| 5 | **De-esser** | Rack sibilance controller | Frequency, Threshold, Range, Split/Wide, Listen, GR LEDs |
| 6 | **Tape Echo** | Three-head tape loop echo (RE-201-style, echo section) | Mode Selector 1-7 (which heads), Repeat Rate (tape speed, glides pitch), Intensity (runs into self-oscillation), Echo Volume, Bass, Treble, Wow/Flutter |
| 7 | **Plate 140** | Steel plate reverb (EMT 140-style) | Decay (0.5-6 s), Pre-delay, Mix, Low Cut, High Cut |

Plus Input/Output trims and a stereo output meter in the top bar.

The order follows the classic approach: drive and shape tone first, the FET grabs the peaks, the opto glues and levels, then de-ess after all the compression and top-end lift, and the echo feeds the plate.

## Presets

- **Amy - Back To Black** - pushed preamp, 8:1 FET into the opto, short tape slap, short bright plate.
- **Amy - Frank** - lighter drive, less slap, tighter room.
- **Buckley - Grace** - cleaner pre, air at 12k, long plate with dreamy heads-2+3 echo.
- **Buckley - Hallelujah** - intimate: no echo, medium plate, gentle compression.
- **Stacked Comp (no FX)** - just pre, EQ and the FET-into-opto stack.

## Building

Built from the repo root with the rest of the project. Pushes to `main` (or the `vocal-chain` branch) that touch `VocalChain/` build the Mac AU + VST3 on GitHub Actions: download **VocalChain-mac-...** (either runner, same plugin) from the latest *Build Vocal Chain* run and follow `INSTALL.txt`.

Local: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target VocalChain_AU VocalChain_VST3`

### Tests

- `Tests/DspTest.cpp` - plain C++ checks of every module (levels, EQ gains, compressor GR, echo timing, plate RT60):
  `g++ -O2 -std=c++17 -IVocalChain/Source VocalChain/Tests/DspTest.cpp -o dsptest && ./dsptest`
- `Tests/Tool.cpp` - configure with `-DVOCALCHAIN_TOOLS=ON`; `VocalChainTool render <dir>` runs a test vocal through every preset (levels, CPU, WAVs), `VocalChainTool shot <file.png> [preset]` draws the UI.
