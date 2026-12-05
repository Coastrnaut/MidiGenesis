# Implementation Plan: Independent oracles in C++, part 2: SMF reader, tempo map, visual feed and bundle

**Branch**: `feat/mg-861-oracles-part2` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/861-mg-861-independent-oracles-in-c-part-2-smf-reader-tempo/spec.md`

## Summary

Port the five Python file-format oracles (`tests/oracles/smf_reader_independent.py`, `tempo_map_oracle.py`,
`visual_adapter.py`, `visual_feed_oracle.py`, `bundle_oracle.py`) and the two Python harnesses that drive the SMF
reader (`tests/scripts/test_smf_reader_independent.py`, `tests/scripts/test_production_oracle_negative.py`) to
standard C++20 oracle programs and CMake script drivers under the MG-843 (R6-267) independence rule. Every one of the
eleven existing CTest names keeps its name and pass expression. A new governance test,
`governance.r6_oracle_smf_parity`, holds the recorded Python verdicts as a standing parity check after the Python
files are gone. The C++ oracles are registered with `mg_add_oracle_target`, so `governance.oracle_independence`
covers them.

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only) for the oracle programs; CMake 3.25+ script mode for drivers
**Primary Dependencies**: none (no product library, no Qt, no third-party library); the shared minimal JSON reader of
the oracle family (`tests/oracles/metric_family/json.cpp`, oracle code, not product code)
**Storage**: files only (reference exports in the build tree, committed planted fixtures under `tests/oracles/fileformat/planted/`)
**Testing**: CTest (`PASS_REGULAR_EXPRESSION`, `FIXTURES_REQUIRED`, `TIMEOUT`), `cmake -P` drivers with `execute_process`
**Target Platform**: Windows x64 build of the repository; the code itself is portable (no OS-specific calls)
**Project Type**: test tooling inside the existing CMake project (tests/oracles only)
**Performance Goals**: each oracle check finishes well inside its CTest timeout (300 s default; parity test 600 s)
**Constraints**: independence rule (no `mg_*` link, no product include directory, no product header, no copied
product code); Qt-free; offline; no download; no `cmd`/`powershell`/Win32; no src/ change
**Scale/Scope**: 4 oracle programs (~1,800 lines), 2 CMake drivers, ~15 planted fixture files, 11 CTest
registrations switched, 1 CTest added

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native Windows toolchain | Pass: MSVC + CMake presets; no WSL/MinGW; the new code is plain C++20. |
| II Local-first, offline, deterministic core | Pass: oracles read local files only; no network; deterministic output; mg_core untouched. |
| III Modular engines, safe optional integrations | Pass: test-only targets, never shipped, no product link. |
| IV Verified MIDI correctness | Pass: strengthens it; the independent SMF reader keeps re-checking every exported MIDI file. |
| V Test-first, evidence-backed | Pass: parity recorded before deletion; planted negatives for every oracle; evidence under `.autonomy/evidence/MG-861/`. |
| VI Honest, measurable quality | Pass: verdict parity measured case by case; differences (if any) recorded, never hidden. |
| VII Provenance, privacy, license | Pass: MIT; no copied code; evidence holds commands, exit codes, counts, hashes only. |
| Scope constraints (Qt-free core, `python -I`) | Pass: no Python remains on these oracle paths; the parity run calls the old Python files with `python -I` once. |

Re-check after design: unchanged (all pass).

## Design

### D1 Shared oracle library sources (tests/oracles/fileformat/)

Plain source files compiled into each oracle target (no static library, so the target list records the real sources):

- `smf.h/.cpp`: strict independent SMF reader written from the SMF 1.0 structure: `MThd` (format 0/1/2, track count,
  division; SMPTE refused), `MTrk` chunks (other chunk ids skipped), 1-4 byte variable-length quantities, running
  status (cleared by meta and SysEx), meta `FF type len data` (End Of Track must be last), SysEx `F0/F7 len data`,
  channel messages with high-bit data refused, note-on velocity 0 as note-off. Event record: tick, kind (note_on,
  note_off, cc, program, pressure, poly, bend, meta, sysex), channel, key, velocity, number, value, meta type, data
  bytes. Helpers: FIFO note spans per (channel, key), tempo list (default 500000 at 0), meter list (default 4/4 at 0),
  seconds-at-tick (same floating-point operation order as Python: `(dt * us) / ppq / 1e6`), bar-to-tick. Error
  messages equal the Python `SmfError` texts.
- `sha256.h/.cpp`: FIPS 180-4 SHA-256 (lower-case hex), standard library only.
- `wav.h/.cpp`: RIFF/WAVE chunk walker: fmt (format tag, channels, rate, block align, bits), data offset and size,
  odd-size padding; the `wave`-module view (PCM or extensible tag, frames = data size / (channels x sample width)) and
  the raw header view used by the feed oracle (frames = data size / block align).
- `pyval.h/.cpp`: a small value type (None, bool, int, float, str, list, tuple) with Python equality (numeric
  cross-type equality, list != tuple) and Python `repr` (single-quoted strings, `None`, `True`, `(a, b)`, `[a, b]`,
  shortest float repr with `.0`), so defect lines read exactly like the Python oracle's
  `<what>: got <repr> want <repr>` lines. JSON values convert to it (integer tokens to int, others to float).

### D2 `mg_oracle_smf` (production oracle, reader dump, reader self-test)

- `mg_oracle_smf EXPORT_DIR [--project FILE.mgproj] [--lanes LANES.json]`: port of `check_export` with every check in
  the same order and wording (stems format/version, smf_export_version 2 or 3 for version 2, song hash/bytes/format/
  division/tracks, tempos, meters, end tick, durations (1e-6), per stem: exclusion reason, hash, bytes, two tracks,
  conductor events (v2, track names stripped) or conductor chunk (v1), track chunk, End Of Track tick, single channel,
  same-key overlaps (v2), note/keyswitch counts, pitch range, first/last tick, duration, program, project notes
  (v2 resolved overlap rule; v1 onset and release multisets), keyswitch spans, clamp and mixed-chord counts,
  articulation controllers, automation lane events (tick or bar points, step or linear with round-half-away)).
  `.mgproj` loading: first line JSON header, body after it without the final newline, universal newlines like Python
  text mode, SHA-256 of the body must equal `contentSha256`.
- `--dump FILE.mid`: JSON identical to Python `json.dumps(..., indent=1)` of the event dicts (key order tick, kind,
  then kind fields; bytes as lower-case hex; ASCII escapes).
- `--self-test`: the folded-in `test_smf_reader_independent.py` cases on in-code bytes (14 reader checks, 9 corrupt
  inputs, round-half-away, linear lane, 3/4 bar ticks, keyswitch expectation); prints
  `smf_reader_selftest: OK (9 corrupt inputs rejected)` or `FAIL <name>` lines (exit 1).
- `--flip-byte FILE OFFSET_FROM_END`: XOR 0x01 into one byte of a copy (driver helper for the negative control;
  CMake cannot write arbitrary binary bytes).
- Exit codes: 0 agreement, 1 mismatch or failure (`production FAILED: <reason>`), 2 usage.

### D3 `mg_oracle_tempo_map FIXTURE [--self-test]`

Exact fractions with 64-bit integers and gcd reduction (all fixture values stay far below 2^63): segment sums for
microseconds, floor inversion per segment, bar-segment walk for `bar.beat.tick`. Same `ERROR ...` lines (fraction
printed `n/d` or `n` when d = 1) and the summary `tempo_map_oracle: OK cases=N probes=M inverse=K`. `--self-test`
mutates the last probe of the first case (`us_num + 1`) and the first inverse of the last case (`tick + 1`) in memory
and requires exactly two mismatches.

### D4 `mg_oracle_visual fixture <visual_events.json> | av <export_dir> | feed <package_dir>`

- `fixture` / `av`: port of `visual_adapter.py` (schema refusal including `version` that is not a JSON integer, time
  checks at 1e-6, energy recomputation at 1e-9, 30 fps frame plan, av manifest, directory listing, WAV view, MIDI
  tempo map via the shared reader, alignment points, first non-zero frame). Lines `fixture ok: v1 ...`,
  `av ok: ...`, `FAIL: <Type>: <message>` (exit 1), usage (exit 2).
- `feed`: port of `visual_feed_oracle.py` (zero tolerance; frames by rational ceiling then adjust; tiling; cue sample
  = round-half-away of the double product `seconds * rate`, clamped; frame by floor division with Python floor
  semantics for negatives). Lines `alignment ok: ...` or up to 50 `MISMATCH` lines and `alignment FAILED: mismatches=N`.

### D5 `mg_oracle_bundle BUNDLE_DIR`

Port of `bundle_oracle.py` on the shared reader: manifest hashes, format 1, division, initial tempo at tick 0 and
0.01 BPM agreement, one End Of Track tick for all tracks, on == off and no stuck notes per track (open count per
channel and key), total note count, `tracks/*.mid` format/division/first tempo, WAV 16-bit stereo, rate and duration
(1 ms). Summary `bundle oracle OK: N tracks, M notes, B.BB BPM, wav S.SSSs`; failure `bundle oracle FAILED: <msg>` (exit 1).

### D6 Driver `tests/oracles/fileformat/ProductionNegative.cmake` (folded-in negative control)

`cmake -DORACLE=<mg_oracle_smf> -DEXPORT=<dir> -DPROJECT=<mgproj> -DLANES=<json> -DWORK=<dir> -P ...`: the clean
reference must pass; then six tampered copies made with `file(COPY)`, `string(JSON ... SET)` (first stem with a file:
note_count, keyswitch_count, last_tick + 1; top-level end_tick + 1), `mg_oracle_smf --flip-byte` (byte -6 of the
first stem) and `file(COPY_FILE)` (song over the first stem) must each exit 1. Prints
`production_oracle_negative: OK (6 tampered exports rejected)`.

### D7 Driver `tests/oracles/fileformat/OracleSmfParity.cmake` (governance.r6_oracle_smf_parity)

Reads `tests/oracles/fileformat/parity-baseline.json` (recorded from the Python oracles at port time) and runs:
(1) reader self-test; (2) dump of `planted/valid.mid` byte-identical to `planted/valid.dump.json` (the Python dump);
(3) the nine `planted/corrupt_*.mid` through `--dump`: exit 1 with the recorded reason; (4) tempo clean summary and
`planted/tempo_mutated.json` with the two recorded `ERROR` lines; (5) visual fixture clean summary and the three
planted refused documents with their recorded `FAIL` lines; (6) production clean export summary shape and a tampered
note count with the recorded `MISMATCH stem N.note_count: got X want Y` shape; (7) feed clean summary shape and a
tampered frame count; (8) CLI bundle clean summary shape and a tampered manifest note count. Prints
`oracle smf parity: <n>/<n> cases` (pass expression). Requires fixtures `production_midi_pkg`, `visual_feed_pkg`,
`cli_bundle`.

### D8 Registration

- `tests/oracles/CMakeLists.txt`: four `mg_add_oracle_target` calls; `governance.r6_oracle_smf_parity`.
- `tests/generators/CMakeLists.txt`: `oracle.visual_feed_alignment`, `oracle.production_midi`,
  `oracle.production_midi_negative`, `oracle.smf_reader_selftest`, `oracle.tempo_map` move out of the
  `if(Python3_EXECUTABLE)` blocks and run the C++ oracle or driver with unchanged pass expressions and fixtures.
- `tests/catalog/CMakeLists.txt`: `oracle.export_bundle`, `oracle.production_midi_fixture` under `MIDIGENESIS_BUILD_QT` only.
- `tests/mgl/CMakeLists.txt`: `oracle.cli_bundle` (no Python condition; `e2e.reference_song` stays Python, part 3),
  `oracle.visual_fixture`, `oracle.visual_av`, `oracle.visual_av_delayed`.
- Python files deleted in the switching commit: the four oracles other than `smf_reader_independent.py`, and both
  harnesses. `smf_reader_independent.py` stays only as the module of `scripts/daw/*_report_compare.py` until MG-862
  (header note; no CTest runs it as an oracle).
- Docs: `docs/guides/visual-bridge.md` and `docs/guides/daw-compatibility.md` name the C++ oracles.

## Files

- New: `tests/oracles/fileformat/{smf,sha256,wav,pyval,production}.{h,cpp}`, `smf_main.cpp`, `tempo_map_main.cpp`,
  `visual_main.cpp`, `bundle_main.cpp`, `ProductionNegative.cmake`, `OracleSmfParity.cmake`, `parity-baseline.json`,
  `planted/*` (valid.mid, valid.dump.json, 9 corrupt_*.mid, tempo_mutated.json, 3 visual_*.json).
- Changed: `tests/oracles/CMakeLists.txt`, `tests/generators/CMakeLists.txt`, `tests/catalog/CMakeLists.txt`,
  `tests/mgl/CMakeLists.txt`, `tests/oracles/smf_reader_independent.py` (header note only), the two guides,
  `.gitattributes` (planted fixtures binary / -text).
- Deleted: `tests/oracles/{tempo_map_oracle,visual_adapter,visual_feed_oracle,bundle_oracle}.py`,
  `tests/scripts/{test_smf_reader_independent,test_production_oracle_negative}.py`.
- Evidence: `.autonomy/evidence/MG-861/parity.md`, `ctest-N-diff.txt`, named-test and full-suite logs.

## Assumptions

- A1 (lead decision, reversible): `smf_reader_independent.py` remains as an imported module of the DAW comparers until
  MG-862; deleting it now would break `governance.daw_reaper_reports` and `governance.daw_ableton_reports`.
- A2: one strict C++ reader replaces the three Python SMF scanners (production, bundle, audiovisual). For well-formed
  files the derived values are identical; a malformed file fails in both languages (exit 1). Recorded in parity.md.
- A3: Python text in exception messages that comes from the interpreter (`OSError` errno text, `KeyError` repr, a
  traceback) is not reproduced byte for byte; parity compares exit codes and the oracle's own summary and defect
  lines, and records interpreter-message differences as such.
- A4: the JSON reader of the metric-family oracle is reused by path (oracle code shared within the oracle family is
  allowed by the rule; it is never product code). Integers in these files stay below 2^53, so the double-based number
  store is exact; the integer/float token kind is kept for the `version` integer test and repr.
- A5: Python float formatting (`%.2f`, `%.3f`) and MSVC `printf` both round the exact binary value correctly, so the
  bundle summary line matches.
- A6: the parity test reads product reference exports through existing CTest fixtures; the recorded verdicts for those
  cases are line shapes (regular expressions), because exact counts move with product changes; exact lines are in
  parity.md.
- A7: the four oracle targets are built in `ALL` so the core and full builds both have them (the generators-area tests
  also run in the Qt-free core build).

## Known issues

- `src/export/visual.cpp` writes a manifest note naming `tests/oracles/visual_adapter.py`; it is pinned export output
  and product source, so it is not changed here (later product feature).
- Evidence files from earlier features name the Python oracles; they are frozen records and stay unchanged.
- Analyze C1 (LOW): spec US2 scenario 2 is proven by the existing planted targets of `governance.oracle_independence`
  (the same list mechanism records every oracle target), not by a planted link on each new target.
- Analyze F1 (LOW): for corrupt files the parity compares the reader's reason text; the Python traceback around it is
  interpreter text (FR-009).

## Project Structure

### Documentation (this feature)

```text
specs/861-mg-861-independent-oracles-in-c-part-2-smf-reader-tempo/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/oracle-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/
├── CMakeLists.txt            (registration, four oracle targets, parity test)
├── fileformat/               (new: C++ oracles, drivers, baseline, planted fixtures)
└── metric_family/json.*      (shared minimal JSON reader, oracle code)
tests/generators/CMakeLists.txt, tests/catalog/CMakeLists.txt, tests/mgl/CMakeLists.txt  (registrations switched)
```

**Structure Decision**: one folder `tests/oracles/fileformat/` for the four new oracle programs and their shared
sources, beside `metric_family/`.

## Complexity Tracking

No constitution violation; nothing to justify.
