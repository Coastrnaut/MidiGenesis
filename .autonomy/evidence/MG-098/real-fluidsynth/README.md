# MG-098 real validation: approved SoundFont + FluidSynth (recorded during MG-294)

Owner approval (2026-11-30): install FluidSynth (LGPL) and a free General MIDI SoundFont, after license checks.

- `downloads.json`: sources, versions, sizes, SHA-256 (matching the publishers' digests) and license evidence of
  FluidSynth 2.6.3 (official GitHub release zip) and FluidR3_GM (MIT, Debian `fluid-soundfont-gm` 3.1-5.3), plus the
  rejected candidate. Both were installed outside the repository; nothing was committed or bundled.
- `20261130T191900Z/`: real render with the Release `fluidsynth_tool` through the run-time loaded
  `libfluidsynth-3.dll` 2.6.3 and `FluidR3_GM.sf2` (approved by SHA-256 in `approval-manifest.json`):
  `report.json` (per piece and preview: WAV SHA-256, duration vs. expected, peak/RMS dBFS, clipped samples,
  non-silence, instrument identities) and `render.log`.

| Piece | Preset / form / seed | Seconds (expected) | Peak dBFS | RMS dBFS | Non-silent | WAV SHA-256 |
|---|---|---|---|---|---|---|
| 1 | synthwave / intro:4,verse:8,outro:4 / 21 | 39.400 (39.400) | -6.20 | -24.65 | yes | `fcca2fdaf6889803f4628a4f3f738451694d664aa7c38b92d54aeca699d37a9b` |
| 2 | jazz / a:8,b:8 / 7 | 28.429 (28.429) | -7.48 | -24.93 | yes | `d72339e8841cb24a70a2abeef7688e9d0c184f408e9dc66a382876316c47edb7` |
| 3 | cinematic / intro:4,theme:8 / 3 | 35.286 (35.286) | -6.65 | -22.48 | yes | `ad65f527f7688ee5d37e831b09eb8ef7c0dfbad35a91c981d15067f0b2b4979a` |

Six instrument previews (one melodic and the drum track per piece) were also rendered: all non-silent, and
preview identity equals full-render identity for every one (0 mismatches). Re-rendering piece 1 with a fresh synth
gave byte-identical WAV output; the Debug build produced the same piece-1 hash.

WAV files are not committed (regenerable; `*.wav` is ignored). They were moved to the developer machine's
`%LOCALAPPDATA%\MidiGenesis\renders\MG-294\20261130T191900Z\` for the pending human listening check.

**Not claimed:** audibility, sound quality and the local speaker check are human-only and remain pending
(`.autonomy/evidence/MG-294/human-validation-pending.md`).
