# RP-642, RP-438, RP-541: the same MIDI on two sound sets, and what the papers say about reproducing

Group R110, 2026-12-23, times in EST. Offline, 0 USD, exploratory. Nobody listened to anything.

**Answer.** Yes for what is measured from sound: with the same MIDI and patch numbers on two General MIDI sets, the crest verdict changes in 9 of 16 songs and the loudest
pitched track in 6 of 16. The verdicts on level, peak, clipping, silence and spectral centroid change in none, because all songs lie inside wide target ranges; the values still move.
The album checks (palette, timbre) read program numbers and no sound, so no sound set can change them, and they cannot warn that a render will differ.

## Method (full plan committed before the first render: a3a20f76fc, 881d69d428)

- **Sets on this machine.** F: `FluidR3_GM.sf2`, the owner's approved font (sha256 `74594e8f…`). G: `gm.dls`, the General MIDI set that comes with Windows (`3229b09b…`), a DLS
  file that FluidSynth 2.6.3 loads. Both have all 128 programs and drums. It is the only second set I found in the places looked at (the product's own font folder, `C:/GIT`
  by name, the Windows driver folder). P: the program's built-in instruments, the only sounds the product itself measures.
- **Songs.** 16 of 32 plans (`main-01` to `main-24` and the eight `docs/lab/songs` plans), drawn with seed 1224, compiled at seed 1 with drop 751711186f; 66 tracks.
- **Player.** 22050 Hz, no reverb or chorus, one gain per set (F 0.7778, G 1.0965) that puts its median RMS at P's median. A first pass at gain 0.2 is the cross-check.
- **Measured with the product's own code** (`metric_tool audio-describe`); the verdict is below, within or above the catalogue's target range. Lead and loudest track: RMS of each track alone.
- **"Depends", fixed before:** a verdict changes in 2 or more songs; or the same song moves by at least half the typical distance between two songs; or fewer than 90% of the 120
  song pairs keep their order; or the loudest pitched track changes in 2 or more songs. One changed verdict is "unclear".
- **Controls, all passed.** 4 of 4 repeated renders equal byte for byte; twice the gain reads 6.02 dB more.

## Result, F against G

| Measured from sound | Verdict changes, of 16 (exact 95%) | Same song F to G / two songs on F, medians | Song pairs in the same order, of 120 | Depends on the set? |
|---|---|---|---|---|
| RMS level (one gain per set) | 0 (0 to 0.21) | 0.85 / 1.69 dB | 92 | value and order, not verdict |
| Peak | 0 | 0.50 / 2.57 dB | 100 (5 ties) | order only |
| Clipping | 0 | none above the limit | - | not tested: almost no clipping |
| **Crest (peak over average)** | **9 (0.30 to 0.80)** | 1.10 / 2.29 dB | 84 | **verdict and order** |
| Silence | 0 | 0.012 / 0.011 | 74 | value and order |
| Attacks per second | 1 (0.00 to 0.30) | 0.68 / 0.92 | 107 | value; verdict unclear |
| Spectral centroid | 0 | 185 / 460 Hz | 91 | order only |
| **Loudest pitched track** | **6 (0.15 to 0.65)** | 10 of 66 track pairs swap | - | **yes** |
| Lead louder than all other pitched tracks | 5 (0.11 to 0.59) | lead's margin moves 1.9 dB, at most 7.0 | - | yes |

- **Why crest changes.** Its upper limit is 18 dB, and both sets lie around it (medians 17.9 and 17.8). On P all 16 songs are inside. At gain 0.2 it is 8 of 16.
- **Where balance moves.** From F to G drums gain 4.3 dB (median of 12), the saw lead (program 81) 3.7 and piano 1.7; synth bass loses 1.7 and distorted guitar 6.3 (one track).
  In main-01, 03 and 16 the bass is loudest on F and the lead on G.
- **The product's own preview differs more.** P against F and P against G: crest verdict 7 and 6 of 16, attacks 8 and 9, loudest pitched track 8 and 11. So a value from the
  preview says little about the same song on a sampled set. The product says so itself ("describes the preview audio, not the composition").

## Limits

- Two sets, one player. G was played by FluidSynth, not by Windows' own synthesizer; part of the difference may come from how FluidSynth reads a DLS file.
- 16 songs of one house style, one seed, 18 programs and drums. The songs share programs, so the intervals are only rough. The limits 2, half and 90% are my choice.
- The catalogue's value for crest stops at 20 dB. My first table used it; with the raw values one ratio went from 0.54 to 0.48. No count of changed verdicts changed.

## What the papers say about reproducing, and what was compared

I read the reproduction passages of the three papers. Main claim: same machine, same build (X1 72 and 60 pairs, X8 183 plans); one earlier build on the same PC; the Linux step on the
same PC; no independent group. **Those match the record.** Four places do not; two say too much or are out of date, two say less than is now known.

**New for RP-541: a second machine did match.** The 132 outputs of X1's inputs are pinned by `regression.x1_census`. I ran it on this PC with drop 751711186f: 132 of 132, and its planted
check passed. The Mac (arm64, AppleClang) ran its full suite on c10e875075 on 2026-12-22: 3,785 of 3,788, the three failures named, none of them this test
(`docs/lab/macos.md` on `platform/macos-arm64`). The test is registered on every system at that commit, is not in the Mac's skip lists, and has the same table (`030401db…`). So this is read from totals; the
test's own log line is not in the repository. It is a later build with portable maths, not the papers' pinned build.

1. `manuscript.md:1639`. OLD: "byte identity on another machine is untested, and with another runtime library it was tested only on the same PC"
   NEW: "byte identity of the pinned build on another machine is untested; a later build with portable mathematics gave the same 132 X1 outputs on a Mac (arm64) as on the study PC, read from the Mac's test totals; with another runtime library the frozen RC1 build was tested only on the same PC"
2. `technical-report.md:2050`. OLD: "Repeat X1 across machines and compilers." NEW: "Repeat X1 with the pinned build across machines and compilers (a later build matched on a Mac, manuscript Section 7.2)."
3. `manuscript.md:2283` (and :2050, short form). OLD: "a rebuild of the same commit gave different bytes for 7 of 8 tool binaries" NEW: "one rebuild of the same commit, on the same PC in
   another folder, gave different bytes for 7 of 8 tool binaries; whether the folder is the cause was not tested". Record: MG-1012 spec, Background.
4. `mgchart-manuscript.md:198`. OLD: "One step is still owed: the same run on a gated build. Research's own" NEW: "Research's own". The same passage reports that run as done on 2026-12-23. Limitation 5 there ("until parity on the gated build") needs the same look.

Also `manuscript.md:1936`: OLD "The renderer is an untested confound for symbolic music." NEW "The renderer matters for what is measured: on a second General MIDI set the loudest pitched track changed in 6 of 16
songs (exploratory, `two-sound-sets-1223.md`); its effect on listeners is untested."

## Outcome lines for the ledger

- **RP-642:** answered, with limits: copies, reprise, decoys and order were tested on 2026-12-22; the album checks read no sound, so two fonts cannot change them; measured from sound, crest changes its verdict in 9 of 16 songs and the loudest pitched track in 6 of 16.
- **RP-438:** needs-run: labels are done and match the record; no equal pair of builds is recorded. The tool is ready (MG-1012); it needs one manual `windows-ci` run with `repro` ticked, 2 to 4 hours.
- **RP-541:** partly answered: 132 of 132 outputs match on this PC, and on the Mac by its test totals. Open: the Mac's log line, recorded model plans on a second machine, an archive with a permanent id, an outside rerun.

## Not checked

- Any third sound set, other seeds, songs with more tracks, the owner's songs, REAPER or Ableton sounds. Whether any difference can be heard.
- The CI pages on GitHub (no network), so whether hosted runs or a `repro` run exist. The papers outside their reproduction passages.
- Scripts, value tables (`pass1.json`, `pass2.json`, `tracks.json`) and MIDI: `C:/GIT/MidiGenesis-tmp/research-r/runs110/`. All audio is deleted.

## Second reading (research lead, 2026-12-23)

- **Counted again with my own code from the stored values:** crest changes its verdict in 9 of 16 songs, the loudest pitched track in 6 of 16. My first
  try gave 5 for crest, because I took `audio.peak_dbfs` minus `audio.rms_dbfs`; the first reads every channel, the second the mono sum. The product's crest
  uses the mono sum for both.
- **The Mac claim holds as worded, from totals only.** At c10e875075 the test is registered without a platform condition, its table is the same
  (`030401db…`), and none of the three named failures is this test. A log line of the test itself on the Mac is asked for.
- **`mgchart-manuscript.md`, limitation 5 stays.** The run on the gated build repeated the judge's verdicts and the MIDI, not every scorer value.
- All five paper changes are made; in the manuscript the renderer sentence keeps "its effect on listeners is untested".
- **Later the same day, the Mac's own line** (`docs/lab/macos.md` on `platform/macos-arm64`, commit 2978d80097, 10:37 EST): `x1_census: OK 132 outputs (60 compile, 72 generate) match
  <repo>/tests/fixtures/x1_census/hashes_v2.tsv`, built from e16ba99584 on macOS arm64 with AppleClang, Release. The table in that commit is the same file as on main. Two notes from the
  Mac: it called ctest on its own build folder, and three one-character edits in two test files were not committed; no product code differed. Both papers now cite this run, not the totals.
