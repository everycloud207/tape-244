# Cassette 4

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
