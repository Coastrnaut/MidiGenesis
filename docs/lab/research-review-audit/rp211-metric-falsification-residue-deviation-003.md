# RP-211 deviation 003: fixtures, hand counts and readings, before any case ran

Date: 2026-12-22 (EST). Status: dated note, committed together with the 38 fixtures (RP-313) and **before any `studio` or
`mgl` command touched any of them**. No metric value of any fixture was seen when this was written.

- Applies to: `rp211-metric-falsification-residue.md` and its deviations 001 and 002. Where this note differs, it governs.
  The record is changed only in the slots it leaves open (sections 5, 6 and 7).
- Read for this note: the record, deviations 001 and 002, the 19 metric cards, `rev12-metric-validity.md` section 8.2,
  the MGL grammar page, the contracts `seam-metrics.md`, `cadence-checker.md` and `key-estimate.md`, and
  `mg1106-port-rules-goldens.md` (sections 0 to 3.8). No metric source code was read. No result of E04, E41 or E64 was opened.
- The hand counts were made from the card definitions, then checked by a small script that reads the fixture text and
  imports no product code.

## 1. Readings taken where the texts differ or are silent

| No. | Question | Reading used |
|---|---|---|
| 1 | Order: the RP-313 brief asks for validation before the fixture commit; deviation 001 (211-1) asks for the commit before any command | Deviation 001. Fixtures, hashes and hand counts are committed first. Validation and a note check follow and are committed. Only then does the first `studio analyze` run. |
| 2 | Binary: the record names the released bin-root `studio` | The research copy named in the RP-313 brief: `C:/GIT/MidiGenesis-tmp/chart2/lock-r2/repin-d68d11025a/bin/midigenesis_ws.exe`, sha256 33bab5a161840a323804ceea76719aad73cb709b2dfa1a226562e965a08c5327. |
| 3 | Flags (211-4) | Old: `studio analyze --all --mgl <fixture> --seeds 1 --json`. New: `studio analyze --all --input <fixture> --json`, listed in `docs/lab/reference/cli/command-catalog.md` (sha256 of the committed file 0ccfed5c4bc66e9b68bfe01cf2cf9a544f0da9f7694985b95a6feb0e4863394a). The fixtures use no engine, so no seed can change a note. |
| 4 | Runs: the record asks for two runs per fixture; the RP-313 brief asks for one | One run per fixture. The "repeat identical" column reads "not checked". |
| 5 | How notes are written | Exact `PATCH` notes with velocity 80 unless the case is about velocity. No engine is used. Sections carry no `ENERGY` except in C14, because `ENERGY` changes velocities. |
| 6 | C08: intervals belong to the segment of their later note, so segment 1 has 7 intervals and the others 8 | The base keeps four identical two-bar segments. Pair 1-2 then has similarity 0 (shifted by one place), pairs 2-3 and 3-4 have 1. All three lie outside the band, so the hand count stays 0/3. |
| 7 | C14: the record rounds r to -1 and +1 | With energies 0.2, 0.5, 0.9 the exact r is -0.996616 and +0.996616. |
| 8 | C15: a way to tag a motif (handoff E4) | A `THEME` played by a track; `docs/lab/reference/mgl/README.md` says its notes are tagged with the theme name. The other notes of version A are `PATCH` notes. |
| 9 | C18: chord map | It follows the written notes in both versions. The metric reads notes only. |

## 2. C13: the planned case cannot move the metric as its card defines it

The card counts notes per bar **of a whole section** and takes the variation **between sections**. The record's edit
(section 2 alternates 4 and 12 notes per bar) keeps the section mean at 8, so the card gives 0 in A and 0 in B. The record
read the card as variation between bars inside a section; under that reading section 2 goes from 0 to 0.5.

C13 is built and scored exactly as the record says, with the card's hand count (0 and 0). Its expected direction stays "+", so if
the metric follows its card, the row will read "falsified on this case" because the case was planned wrongly. An extra pair
**C13x** (section 2 with 16 notes in every bar, hand count 1/3) is added now, before any run. It is reported in its own row and
never enters the counts of 19.

## 3. Hand counts (exact)

| Case | A | B | How it is counted |
|---|---|---|---|
| C01 | 8/16 = 0.5 | 16/16 = 1 | list of deviation 001; the melody is the only pitched track (K-5) |
| C02 | 0/4 = 0 | 4/4 = 1 | leaps +7, -5, +7, -7; next interval 1 or 2 semitones; only its sign changes |
| C03 | 0/4 = 0 | 4/4 = 1 | leaps +7, -7, +7, -7; next three 1, 2, 1 semitones onward (A) or back (B: 4 of 7, at least half) |
| C04 | 0.5 | 0.5 + 40/64, clamped to 1 | 16 notes on the beat, 16 off, two tracks |
| C05 | 4/15 = 0.266667 | 12/15 = 0.8 | no repeated notes |
| C06 | 0/13 = 0 | 8/13 = 0.615385 | 13 groups of 4 intervals; 4 of them occur twice in B |
| C07 | 0 | 0.991313 | list of deviation 001 |
| C08 | 0/3 = 0 | 3/3 = 1 | similarities A 0, 1, 1; B 1/2, 3/8, 3/8 |
| C09 | 0/4 = 0 | 4/4 = 1 | last chord of each section |
| C10 | 13/147 = 0.088435 | 1 | shared onsets A 1/3, 1/7, 0, 0, 0, 0, 1/7 (mean of 7) |
| C11 | 0 | 12/24 = 0.5 | medians 60 and 60; 60 and 48; 7 notes per track |
| C12 | 0/20 = 0 | 9/20 = 0.45 | 5 melody notes and 4 pad notes collide |
| C13 | 0 | 0 (card) | densities 8, 8 and 8, 8; see section 2 |
| C13x | 0 | 1/3 = 0.333333 | densities 8, 8 and 8, 16; mean 12, population deviation 4 |
| C14 | 0.001692 | 0.998308 | (r + 1) / 2 with r = -/+ 2.8 / sqrt(0.246667 x 32) |
| C15 | 1/4 = 0.25 | 4/4 = 1 | sections in which the theme plays |
| C16 | 0 | 1 | last chord G or C |
| C17 | 0 | 72/127 = 0.566929 | 21 notes; sorted places 19 and 1 (from 0): 116 - 44 |
| C18 | 0/2 = 0 | 2/2 = 1 | D minor to F; G to C, both in root position; key by notes C major in both (Krumhansl-Kessler sums) |
| C19 | 8/16 = 0.5 | 16/16 = 1 | equal quarter notes; each moved note goes to a chord tone 1 semitone away |

## 4. After validation

A fixture that is refused, or whose compiled notes differ from this table, is fixed under deviation 001, 211-1 step 2, before any
`studio analyze` call on it. The compiled MIDI file is read with a separate small reader: note count, onset, length, pitch and
velocity of every written note. For C15 the motif tags are read from the compiled score.

### Validation result (2026-12-22 EST, after fixture commit c984aef6bf, before any `studio analyze`)

- `midigenesis.exe mgl validate` (same folder, sha256 0f8e3df438520f925c9fe6f2fc73085c753ea1778f3575a26f543f59935c8deb): 40 of 40 accepted, no warning. `mgl compile`: 40 of 40.
- The compiled MIDI and project files hold exactly the written notes, chords and sections in all 40 files. No fixture was changed.
- C01 has one pitched track, the melody (K-5). C15 has tagged notes in section 1 only (A) and in all four sections (B).
- One side effect not listed in the record: in C15 the theme's notes have velocity 90 and the `PATCH` notes 80, so
  `expression.velocity_range` can differ between C15 A and B.
