# Research: MG-4576

## R1. Today, by run on fc642405e1

VIBES E3 F3 F6 and GTR A5 A#5: no message from `chart lint` or `midi-export`. By reading: `factory.judge.range` gives "N notes outside the range of LANE
(from TIME)"; ranges exist for funk only.

## R2. Whose range?

- **Decision**: the judge's list, shared. **Rationale**: a second list would drift. **Alternative**: ranges from the key map only; there is none for funk.

## R3. Kits

- `mg.kit.keymap/1` knows silent and untested keys. Maps in the project: industrial full4 and full5.
- **Decision**: accept any map file; ship none new. **Alternative**: write Music's kit into the program; its measurements are Music's, and kits change.

## R4. Refuse or warn?

- **Decision**: warn. The judge already decides (more than 8 notes and more than a tenth of the lane). **Alternative**: refuse; would block unattended runs.

## R5. After Music's answer and research's reading

- **Finding**: by Music's count, finished renders have notes on keys where the kit is silent, mostly chord-guitar notes above the last sounding key. It's
  worked out from the keys, not heard in each render. The counts and the map stay outside the project.
- **Three states.** **Decision**: a key is silent only if tested. **Alternative**: `keyState` as it is; it calls keys silent that nobody tested when a map
  lacks `probed`.
- **Lanes by number.** **Decision**: exact code, exact name, then number. **Finding** (research's script): the word match gives GTR no lane with a map of
  codes, and SYNB, GTS, EP and TENOR another instrument's lane. **Alternative**: only exact names; then a map with other words beside the number, as
  real ones have, checks nothing.
- **Lanes of the other dialect.** Number 11 is GTR in funk and SEQ in industrial, number 9 SYNB and BASS (`src/mgl/chart_reader.cpp`). **Decision**: tell a map of
  the other dialect by its exact names.
- **Kit hash.** **Decision**: `--kit FILE`. **Alternative**: a hash as text; easier to mistype, and the file is at hand where one renders.
- **Bar.** **Decision**: `hit.written`. An early note on beat 1 starts in the bar before.
- **`studio chart check --lanes`** takes the caller's list and gives the error `chart.lane.out_of_range` with a line and no bar. **Decision**: leave it.
- **Alone.** The feature needs no version of the chart language and no other chart feature. `HitPlace::written` exists.

## R6. Read before the code (T001, at 5403759da5; by reading, and by run on the read-only build of fc642405e1)

- The example charts give no range message there: `midi-export` prints only its summary line for VIBES on E3 and for GTR on A5.
- Neither command has `--keymap` or `--kit`. `readKeymap` accepts a map with `sources` and keeps it, so `sources.kit_file.sha256` can be read.
- The prefix `chart.range.` is read as an error by nothing in src/orchestration, src/cli or src/gui; the codes stand in the error table of
  src/mgl/chart_codes.cpp, which this feature doesn't touch.
- Output of the two commands: tests/cli/chart_louder_hit.cmake wants nothing on standard error for a clean export, and
  tests/cli/chart_early_note_bytes.cmake compares the standard error of every chart fixture with an older program. No fixture has a funk note out of
  range (95 exported and read by a script). **Decision**: a clean export stays silent; only `chart lint` prints "No kit was checked".
- **Read again at main 8bac560fe5 (2026-12-31, by reading).** The two commands have `--keymap` and `--kit` now, by this feature; the lines above say how it was before.
  - The prefix `chart.range.` stands in two places of src: src/analysis/lane_ranges.cpp gives the warnings `instrument`, `kit_silent` and `kit_untested`;
    the table in src/mgl/chart_codes.cpp holds the errors `midi_note`, `tempo`, `swing`, `value`, `late`, `unit`, `bars` and `length`. Nothing in src or
    scripts takes the prefix alone for an error.
  - Tests that name such a code: tests/analysis/mg4576_range_check.cpp, tests/cli/range_before_render.cmake, tests/mgl/chart_format3_check.cpp.
  - Programs that read the output of the two commands: scripts/experiments/review/chart_review.py, arm.py, coverage.py, experiment.py and morph.py, with
    their tests; the chart and factory tests in tests/cli.
  - The MCP tool chart.export_midi gives no range warnings: nothing in src/mcp uses src/analysis/lane_ranges.cpp. `chart.check` there compares only
    with a list of lanes that its caller gives. FR-001 to FR-004 speak of the two commands only, so this is no gap of this feature.
