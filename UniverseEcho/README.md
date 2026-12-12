# Jones Universe Echo (UE-201)

![Jones Universe Echo](screenshot-lid.png)

Front panel laid out like the original: silver name strip, black panel with the green Mode Selector and green echo/tone panels, chrome knurled knobs, dark VU meter with peak lamp, power switch, and the silver jack strip with the Echo/Normal slide switch in the instrument box. Above it, the tape transport (tape loop, erase/record/playback heads lighting up per mode, capstan turning at the motor speed, spring tank). **Close Lid** hides it for a smaller window.

![Lid closed](screenshot.png)

A three-head tape echo with spring reverb (AU / VST3), modelled as closely as possible on the classic 1974 Japanese tape echo / spring reverb unit. Not affiliated with Roland; the original is referred to only to describe what's modelled.

## Front panel (as on the original)

- **Instrument Volume** - the input; unity at 5. Push it past 5 and the input amp starts to break up, which colours the echoes and the reverb. **Peak** lamp and an input **VU** meter.
- **Power** - off takes the unit out of circuit and clears the tape (handy for stopping a runaway).
- **Echo / Normal** (slide switch in the Instrument box) - Normal cuts the signal going onto the tape, but echoes already on it carry on (the classic dub move).
- **Mode Selector**, 12 positions:

  | Mode | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
  |---|---|---|---|---|---|---|---|---|---|---|---|---|
  | Heads | 1 | 2 | 3 | 2+3 | 1 | 2 | 3 | 1+2 | 2+3 | 1+3 | 1+2+3 | - |
  | Spring | | | | | yes | yes | yes | yes | yes | yes | yes | only |

- **Repeat Rate** - motor speed. Head 1 69-177 ms, head 2 131-337 ms, head 3 189-489 ms, the original's measured times. Turning it while echoes are playing bends their pitch, as the tape speeds up or slows down.
- **Intensity** - feedback. One head starts to run away at about 7.5; with two or three heads it happens sooner (about 6.8 and 6.3).
- **Echo Volume**, **Reverb Volume**.
- **Bass / Treble** - on the echoes only (not the dry signal or the reverb). Flat at 5.

## Universe extras (not on the original)

- **Output Volume** and **Tape Age** sit where the original's mic volume knobs are (a plugin has one input).
- **Tape Age**: New / Used / Old - wow and flutter depth, top-end loss, hiss and oxide wear.
- **Splice** - the tape loop's splice coming round: a small dropout as it passes each head and a speed bump through the capstan.
- **Dry** - turn off for use on an aux send.
- **Presets**, **Close/Open Lid**.

## How it's modelled

- **Tape by position, not delay time.** Every sample written to tape remembers where on the loop it went; each playback head reads whatever is physically under it now. Speed changes (Repeat Rate, motor inertia, wow, flutter, the splice) therefore affect echoes the way real tape does, with each head hearing them differently.
- **Record/playback chain**: record-amp pre-emphasis, tape saturation, bias hiss; playback de-emphasis, head bump and gap loss that follow tape speed (slower = darker, lower bump). Every repeat goes round the loop again, so repeats darken and soften.
- **Transport**: capstan motor inertia (~0.35 s), capstan and pinch-roller flutter that scales with speed, tape stretch that repeats once per loop, scrape flutter, and the splice.
- **Head mixing**: heads are summed through a resistor network, so multi-head modes don't double the level but do run away sooner.
- **Spring tank**: three springs, each a delay loop with 60 stretched all-pass stages for dispersion (the falling "boing" chirp), damping, tension wobble, and coil drive/pickup filtering. Fed from the direct signal plus the echoes (modes 5-12). Decay about 2 s.
- **Mono**, like the original: stereo input is summed and the output is sent to both sides.

## Building

Pushes that touch `UniverseEcho/` build the Mac AU + VST3 on GitHub Actions (*Build Jones Universe Echo*); download **JonesUniverseEcho-mac-...** (either runner, same plugin) and follow `INSTALL.txt`.

Local: `cmake -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --target UniverseEcho_AU UniverseEcho_VST3`

Tests: `g++ -O2 -std=c++17 -IUniverseEcho/Source UniverseEcho/Tests/DspTest.cpp -o uetest && ./uetest` checks head times against the original, unity gain, runaway thresholds, mode 12, Echo/Normal, pitch bend on speed change and the spring decay.
