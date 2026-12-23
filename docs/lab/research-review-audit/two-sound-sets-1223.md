# RP-642, RP-438, RP-541: the same MIDI on two sound sets, and what the papers say about reproducing

Group R110, 2026-12-23, times in EST. Offline, 0 USD, exploratory. Nobody listened to anything.

## Plan of the measurement (written and committed before the first render)

**Question.** Does a value or a verdict that is measured from sound change when the same MIDI, with the same patch numbers, is played with
another sound set?

**Sound sets on this machine.** F: `FluidR3_GM.sf2` (approved, sha256 `74594e8f…`). G: `gm.dls`, the General MIDI set that comes with Windows
(`C:/Windows/System32/drivers/gm.dls`, sha256 `3229b09b…`). It is a DLS file, not an SF2 file; FluidSynth 2.6.3 loads it, and both sets have all 128
programs and a standard drum kit. P: the program's own built-in instruments (`midigenesis-osc-v1`), the only sounds the product measures itself.
Nothing was downloaded or installed.

**Songs.** 16 plans, drawn with `random.Random(1224).sample` from 32 sorted by name: `tests/fixtures/r6/main/songs/main-01` to `main-24` and the eight
`docs/lab/songs/*_E.mgl` and `*_H.mgl`. Compiled at seed 1 with drop 751711186f. 66 sounding tracks, each also written to its own file.

**Player.** `fluidsynth -R 0 -C 0 -r 22050 -O s16`, the rate of the product's preview. One gain per set, never per song: first pass at 0.2 for both; then each
set gets the gain that puts its median RMS over the 16 songs at the median of P. All verdicts come from the second pass. P comes from
`midigenesis analyze FILE.mid --all`, which plays its own preview at 22050 Hz.

**Measured, with the product's own code** (`mg_core_tests metric_tool audio-describe`): the seven `audio.*` values, and the verdict below, within or above
the catalogue's target range (the rule of `interpretMetric`, `src/analysis/metric_style.cpp:117`). From the single tracks: RMS and spectral centroid,
for "which pitched track is the loudest" and "is the lead louder than all other pitched tracks". The lead is the first of LEAD, MELODY, HORN, FIDDLE, FIDDLE_A
or VIOLIN that the song has.

**What counts as "depends on the sound set", F against G, per measure:**
- a verdict: at least 2 of 16 songs change it;
- a value: the median difference between the sets for the same song is at least half the median difference between two songs on set F
  (for levels after the one gain per set);
- an order: fewer than 90% of the 120 song pairs keep their order;
- balance: the loudest pitched track changes in at least 2 of 16 songs.

**What counts against it:** none of these. One change of 16 is reported as unclear. P against F and P against G are shown beside it, as the product measures only P.

**Controls.** Two songs are rendered twice per set and must be equal byte for byte. F against F must give no change. F at twice the gain must read 6.0 dB more RMS. If
a control fails, the result is void.

**Known before the run.** The album palette check reads program numbers and never a sound (`rp581-rp642-rp539-album-errors.md`), so a sound set cannot change it.
Gain moves every level, so an absolute level says little; that is why each set gets one gain. I expect the centroid to depend on the set.
