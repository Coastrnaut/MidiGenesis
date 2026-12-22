# Three offline protocols: P-582, P-768 and P-M1 (2026-12-22)

Protocols: `rp-loop-l.md` (P-582, P-768) and `rp-loop-m.md` (P-M1). No model call, no network, 0 USD. Nobody listened to
anything. The questions, inputs, commands and pass rules below were committed before the first result; results follow in
later commits.

**Programs.** The research copies built from commit d68d11025a, which is older than main. SHA-256:

| program | sha256 |
|---|---|
| `midigenesis.exe` | `0f8e3df438520f925c9fe6f2fc73085c753ea1778f3575a26f543f59935c8deb` |
| `midigenesis_ws.exe` | `33bab5a161840a323804ceea76719aad73cb709b2dfa1a226562e965a08c5327` |
| `mg_core_tests.exe` | `488a97c30aa3c34a336acac6ea13c2a370592d3f37f3d8c2eed03e4dd01f4a48` |

**Can this build run them?** Commands and flags were checked before anything was measured.

| protocol | state | reason |
|---|---|---|
| P-582 | not run on this build | `mg_core_tests --list` has no `originality_error_rates_check`; calling it gives "no test program named", exit 2 |
| P-768 | run, 96 of 96 | all commands, both engines and both parameters exist |
| P-M1 | not run on this build | `studio album duplicates` refuses `--controls` ("unknown option", exit 2); `studio album links` exists |

The two missing pieces are on main. Nothing was put in their place.

## P-582 (RP-582, RP-643): not run on this build

- Question: how often does the overlap screen miss a planted copy, or report one that is not there, per kind of copy and mode?
- Input: none; the test program makes its own songs (13 kinds, 20 pairs each, 3 modes).
- Command: `mg_core_tests originality_error_rates_check measure`, once.
- Pass rule: none. Valid when the totals equal the table in `rp-loop-l.md`.

## P-768 (RP-768)

- Question: do the two sentence engines reuse their material without copying bars when a unit is 1, 2, 3 or 4 bars long?
- Input: copies of the four `docs/lab/songs/*_E.mgl`, SHA-256: folk_hill_road
  `f3f6d5e47ce0d7460cec4516a3fca685f1773be4b28710c561129c6a83a5712c`, lofi_window_seat
  `4634cd2ee3c808700a43ed1d7dd08b77089c0b5e36741ba48524e57604708c0e`, pop_paper_planes
  `762509eb3c2a8658ec23143d2128684cc12ea1d658189b136f04c115bd022240`, synthwave_night_drive
  `2eb242168ebdacb50c649deb3fbed1405194792d4aca0a301236359deec2bba6`.
- Change to each copy: on the one lead track, `ENGINE x` becomes `ENGINE phrase_sentence` or `ENGINE phrase_compound_period`,
  with `PARAM chord_snap = 1; PARAM unit_bars = N` for N = 1, 2, 3, 4. All 32 plans pass `mgl validate`.
- Commands, for seeds 1, 2 and 3 (96 results): `midigenesis mgl compile PLAN --seed N --out S.mid --project S.mgproj`, then
  `midigenesis_ws studio analyze --all --input S.mgproj --json`.
- Figures: `song.melody_strong_beat_chord_tones` (share of strong-beat lead notes that are chord tones),
  `melody.motif_recurrence`, and from `lead_repetition` the bar copies in a row, the share of copied bars and the longest repeat.
- Pass rule, per engine and size over its 12 results, on unrounded values: mean chord tones at least 0.85, mean recurrence at
  least 0.75, no result with recurrence under 0.70, and at most 1 bar copy in a row in any result. A result that is missing
  makes the row fail. The share of copied bars and the longest repeat have no limit. Sizes 1 and 3 have no earlier numbers, so a
  miss there is a finding, not a regression.
- Script: `C:/GIT/MidiGenesis-tmp/research-r/runs-2/p768.py`, SHA-256
  `3d950433f2729a39edb7d4a9fa8136eacbe8426437002f503670f3cb105f9628`. Eight batches of 12, one program at a time.

### Results of P-768

96 of 96 results were produced; no call failed. Three of the eight rows pass, five fail.

| engine | bars per unit | results | chord tones, mean | chord tones, lowest | recurrence, mean | recurrence, lowest | most bar copies in a row | copied bars, mean share | longest repeat, bars | rule |
|---|---|---|---|---|---|---|---|---|---|---|
| `phrase_sentence` | 1 | 12 | 0.985 | 0.905 | 0.915 | 0.853 | 2 | 0.197 | 8 | fail |
| `phrase_sentence` | 2 | 12 | 0.941 | 0.836 | 0.868 | 0.805 | 0 | 0.000 | 8 | pass |
| `phrase_sentence` | 3 | 12 | 0.897 | 0.820 | 0.612 | 0.431 | 0 | 0.000 | 4 | fail |
| `phrase_sentence` | 4 | 12 | 0.978 | 0.961 | 0.752 | 0.676 | 0 | 0.000 | 4 | fail |
| `phrase_compound_period` | 1 | 12 | 0.977 | 0.838 | 0.870 | 0.783 | 1 | 0.202 | 8 | pass |
| `phrase_compound_period` | 2 | 12 | 0.928 | 0.764 | 0.824 | 0.764 | 0 | 0.000 | 8 | pass |
| `phrase_compound_period` | 3 | 12 | 0.874 | 0.839 | 0.637 | 0.570 | 0 | 0.000 | 4 | fail |
| `phrase_compound_period` | 4 | 12 | 0.928 | 0.777 | 0.746 | 0.687 | 0 | 0.000 | 4 | fail |

"Copied bars" are bars equal to the bar directly before.

- **Size 1.** `phrase_sentence` fails on one result of 12: pop_paper_planes, seed 1, plays one bar three times in a row (2 copies).
  The other 11 have 1. `phrase_compound_period` passes. In both, about one bar in five copies the bar before.
- **Size 2** (the default) passes for both engines. No bar copies the bar before.
- **Size 3.** Both engines miss the recurrence limits clearly: 11 and 10 of 12 results are under 0.70, in all four songs.
- **Size 4.** Both miss narrowly. `phrase_sentence` passes the mean, but one result (pop_paper_planes, seed 1) is 0.676.
  `phrase_compound_period` has a mean of 0.746 against 0.75, and one result (pop_paper_planes, seed 2) is 0.687. The technical
  report asked only 0.85 and 0.7 of size 4; the pass rule of this protocol is stricter and was not changed.
- Mean chord tones pass in all eight rows. No row fails on them.

**What this shows.** On this build, with chord snap on, the default size does what was asked. Three-bar units repeat much less of
their own material than the limit asks. One-bar units can repeat a bar twice more in a row.
**What it does not show.** Nothing about how the songs sound. Four songs and three seeds are few, and the 12 results of a row are not
independent. The limits are proposed ones, not measured against listeners. The reason for the low figures at size 3 was not
studied. Main may behave differently: the build is older.
**Changes to the protocol:** none. Choices the protocol left open, fixed before the first result: the metric names, unrounded values,
and that a missing result fails a row.

Outputs are in `C:/GIT/MidiGenesis-tmp/research-r/runs-2/p768/` (plans, MIDI, projects, analysis, and eight `rows-*.json` with every
figure and MIDI hash). The list of the row files' SHA-256 sums has SHA-256 `767b25b9faaa7d5e572c689ca7af7c814f9c9a68b2c6d2e614232960e39fd9e6`.

## P-M1 (RP-539, RP-581, RP-642): not run on this build

- Question: how often do the album checks report shared or copied material in songs that are unrelated?
- Input: `tests/fixtures/r6/main/songs/main-05` to `main-24`, five albums of four songs in file order, 30 pairs. The list of
  their SHA-256 sums (`sha256sum` format, 20 lines) has SHA-256 `53be9ca3ce74972a49fe8df883eab8111916a4c72fa5cc312b34511331405691`.
- Commands per album: `studio album create --file` with `album-empty-bible.json`, four times
  `studio album add-track --mgl FILE --id ID`, then `studio album links --json` and
  `studio album duplicates --controls --json`.
- Pass rule: every transposed and time-scaled copy is caught, and at most 1 of 30 pairs is flagged. Every flagged pair is read by
  hand. The miss rate for changed mode has no pass rule.

## P-582 on a newer build (research lead, 2026-12-22 13:50 EST)

The ungated build `build-proto-49b6103a98` has the check (`mg_core_tests.exe`, sha256 74d204040cf6e2416962836515fabb5782b0d38a3d361d0e3688f83d2735ae99).
Run once: `originality_error_rates_check measure`, exit 0. **The totals equal the published table, so the run is valid:**
`top` misses 100 of 160 copies with 10 of 100 false hits; `all_voice` 20 and 82; `combined` 20 and 9.

Copies found, of 20 each:

| Kind of copy | top | all_voice | combined |
|---|---|---|---|
| exact, transposed, short passage | 20 each | 20 each | 20 each |
| changed notes, other rhythm, inner voice | 0 each | 20 each | 20 each |
| added notes | 0 | 20 | **0** |
| split over two tracks | 0 | **0** | 20 |

False hits in `combined`: common figure 5, below the minimum length 2, same scale 1, same rhythm 1, unrelated 0. So `combined` is
the best single mode, but a copy with added notes gets past it. The pairs are made up and say nothing about real music.

**P-M1 still waits:** this build refuses `studio album duplicates --controls` as well (exit 2). My first try stopped there; no result was read.
