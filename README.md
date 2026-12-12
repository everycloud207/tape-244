# Cassette 4

This repo holds four things:

- **Cassette 4** - a cassette tape plugin (AU / VST3) for Logic and other DAWs.
- **Cassette 4 Studio** - a standalone 4-track cassette recorder app for the Mac, laid out like an early-80s portable studio. See below.
- **Vocal Chain** - a full vocal channel strip plugin (preamp, program EQ, FET + opto compressors, de-esser, tape echo, plate). See [`VocalChain/README.md`](VocalChain/README.md).
- **Jones Universe Echo** - a three-head tape echo with spring reverb, modelled on the classic 1974 tape echo. See [`UniverseEcho/README.md`](UniverseEcho/README.md).

Not affiliated with TEAC/Tascam or any tape manufacturer; names are used only to describe the sounds being modelled.

## Cassette 4 (plugin)

A 4-track cassette tape plugin (AU / VST3) for Logic and other DAWs, modelled on the sound of early-80s portable cassette multitrackers.

## Signal chain

1. **Input** – drive level into the tape. Push it for more saturation.
2. **EQ** – low shelf (100 Hz), sweepable mid (250 Hz–5 kHz), high shelf (8 kHz).
3. **dbx NR** – type II style noise reduction: high-frequency emphasis and 2:1 compression before the tape, 1:2 expansion after. Tape errors between the two give the classic dbx "breathing".
4. **Tape** – asymmetric saturation, head bump, low-end roll-off, high-frequency loss (**Age**), **Wow**, **Flutter** and **Hiss**.
5. **Output** and **Mix** (dry/wet).

## Building

Every push to `main` builds the Mac plugin on GitHub Actions (see the **Actions** tab). Download `Cassette4-mac` from the latest run and follow `INSTALL.txt`.

Local build: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`

## Cassette 4 Studio (app)

A 4-track, 4-channel cassette multitracker you can record into from your audio interface.

- **Channels 1-4:** input selector (Mic/Line, Off, Tape), trim with overload LED, two-band sweep EQ (62 Hz-1.5 kHz and 1-8 kHz, +/-15 dB), aux send (Pre/Off/Post) with level and pan, pan, fader.
- **Record function:** Sync or 4-Channel mode; Buss L to Track 1/Safe/Track 3, Buss R to Track 2/Safe/Track 4. Bouncing works like the real thing: put source tracks' channels on TAPE and route them to a free track.
- **Monitor:** Remix, Cue (tape cue mix + buss monitor, for overdubs) and Aux; tape cue level and pan per track; phones level.
- **Deck:** play, record, punch in (R while playing) / punch out (PLAY), pause, wind, reel counter with reset and zero return, +/-15% pitch, dbx on/off.
- **Tape:** dbx II style compander, saturation, head bump, HF loss, hiss, crosstalk, wow & flutter, dropouts with wear. Every bounce is another generation, so hiss and loss build up.
- **Tape stocks:** TDK SA, TDK SA-X, Maxell UD-XLII, Maxell XLII-S, Sony UX-S, BASF Chrome Extra II, Tascam 424 Studio, TDK D (Type I) and TDK MA (metal) - each heard as it would sound on a machine aligned for Type II.
- **Projects:** saved as a `.cassette4` folder (four tape-track WAVs + settings). **Export Tracks as WAV** renders each track off tape; **MIXDOWN REC** records the master bus to `~/Music/Cassette 4/Mixdowns`.
- Audio interface outputs 1-2 carry the monitor/phones feed; outputs 3-4 (if present) carry the Line Out mix.
