# Implementation Plan: Independent oracles in C++, part 1: metric families and the independence rule

**Branch**: `feat/mg-843-oracles-part1` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/843-mg-843-independent-oracles-in-c-part-1-metric-families/spec.md`
**Feature**: MG-843 (R6-267), theme T34 (portable C++ tooling), kind build, predecessors R6-260 (MG-836), R6-249, R6-250.

## Summary

Port `tests/oracles/metric_family_oracle.py` (1,517 lines) to a standalone C++20 program
`mg_oracle_metric_family` (sources under `tests/oracles/metric_family/`) that uses only the C++ standard library:
its own JSON reader, its own 16-bit PCM WAV reader/writer, its own FFT and its own implementation of every metric
family formula, written from the Python oracle (never from the product sources). The product data still comes from
the existing `metric_tool` program of `mg_core_tests`; a CMake script driver (`cmake -P`) runs those product commands
with `execute_process` and the C++ oracle compares. `oracle.metric_families` keeps its name and summary line.
A new CMake module `cmake/MidiGenesisOracles.cmake` registers oracle targets and writes a build-generated target
list; `governance.oracle_independence` checks that list (and a planted list with a target linking `mg_core`), and
`governance.r6_oracle_metric_family_parity` proves the recorded value count and the planted-defect detection. The
Python oracle is deleted in the commit that switches its CTest registration, after side-by-side parity is recorded in
`.autonomy/evidence/MG-843/parity.md`.

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only) for the oracle; CMake >= 3.25 script mode for drivers
**Primary Dependencies**: none (the oracle links no library); the product data source is `mg_core_tests metric_tool`
**Storage**: build-tree work directory `${CMAKE_BINARY_DIR}/tests/metric_family_oracle*` (dumps, WAVs, JSON outputs)
**Testing**: CTest (`oracle.metric_families`, `governance.oracle_independence`, `governance.r6_oracle_metric_family_parity`)
**Target Platform**: Windows x64 presets; the code itself is portable (no Windows-only headers or calls)
**Project Type**: test tooling (tests/ and cmake/ only)
**Performance Goals**: `oracle.metric_families` within its CTest timeout (600 s); about 31 product tool runs
**Constraints**: independence (no `mg_*` link, no product include directory, no `midigenesis/` header include, no
copied product code); portable rule (no windows.h, COM, .NET, Win32, `cmd`, `powershell`); Qt-free; offline; no
download; no `src/` change
**Scale/Scope**: 7 reference fixtures, 7 analytic PCM clips, 15 metric families; one oracle target plus two planted
targets (never built)

## Constitution Check

- I Native Windows toolchain: MSVC + CMake presets; the new code is standard C++20 and builds with the existing presets. PASS
- II Offline, deterministic core: no network, no provider, no download; mg_core untouched and still Qt-free. PASS
- III Modular engines: the oracle is a separate test program, not linked into any product target. PASS
- IV Verified MIDI correctness: the oracle keeps checking the metric values computed from MIDI fixtures. PASS
- V Test-first: the two named tests are written first and fail before the oracle/target list exists; evidence logs
  with sha256 under `.autonomy/evidence/MG-843/`. PASS
- VI Honest quality: parity is measured side by side; no claim beyond recorded counts. PASS
- VII Provenance and license: original code (port of the project's own MIT oracle); no attribution lines. PASS
- C++-first tooling (owner 2026-12-04): Python removed from this oracle path. PASS

## Design

### D1 Oracle program `mg_oracle_metric_family` (tests/oracles/metric_family/)

- `json.h/.cpp`: minimal JSON value + recursive-descent parser (objects keep insertion order, numbers as double with
  an integer flag, strings with escapes, bools, null). Own code, not the product JSON.
- `wav.h/.cpp`: write and read 16-bit little-endian PCM RIFF files (portable byte handling).
- `families.h/.cpp`: pitch, interval, harmony.ext, voice, tension, rhythm.ext, groove, texture, form, development,
  expressive (note families) and audio (descriptors, own radix-2 FFT), each a function from a parsed dump to an
  ordered map `metric id -> optional<double>` (unknown = empty).
- `checks.cpp`: analytic clips with closed forms, diversity, adherence, localization checks, comparison, counting.
- `main.cpp`: two subcommands:
  - `plan <work> [fixture ...]`: writes the analytic WAVs to `<work>/pcm/`, `<work>/fixtures.txt` and
    `<work>/plan.txt` (one product step per line: `<output file or ->` TAB `<arg>` TAB ...). Steps: `dump <fx>`,
    `audio-describe <wav>` per clip, `audio-render <fx> <wav>` per fixture, `diversity` (only when every batch fixture
    is listed), `adherence <fx>` for c_major_song, reference_trance, drums_only when listed, `localize <fx> <metric>`
    for c_major_song, syncopated_expressive when listed and the three localize metrics.
  - `check <work> [--perturb <case>:<metric>:<delta>] [--flip-unknown <case>:<metric>]`: reads the outputs, prints one
    defect line per mismatch and `metric_family_oracle: <N> values checked over <F> fixtures, <M> mismatches`; exit 0
    without mismatches, 1 with mismatches, 2 on unreadable input (message names the file). The two options plant a
    defect into the product value of a dump metric in memory (test support for the parity test only).
- Numeric rules copied from the Python oracle semantics: floor division/modulo (non-negative modulo helper), Python
  `round` = round-half-even (`std::nearbyint`), `floor(x+0.5)`, first-index `max`, ordered set/tuple comparisons,
  tolerances abs 1e-9 (note metrics, localization raw), relative 1e-9 (audio), 1e-12 (diversity, deviations),
  closed-form audio tolerances.

### D2 Driver `tests/oracles/metric_family/MetricFamilyOracle.cmake` (cmake -P)

Inputs `-DORACLE=<exe> -DTOOL=<mg_core_tests> -DPROGRAM=metric_tool -DWORK=<dir> -DMODE=run|parity
[-DBASELINE=<json>]`. Steps: clean `WORK`; run `ORACLE plan`; for each plan line `execute_process(COMMAND TOOL PROGRAM
args OUTPUT_FILE ... RESULT_VARIABLE ...)` with a per-step timeout, failing (`message(FATAL_ERROR)` naming the step)
on a non-zero exit; then
- `MODE=run`: `ORACLE check WORK`, echo its output, fail on non-zero (CTest also requires `PASS_REGULAR_EXPRESSION
  "fixtures, 0 mismatches"`).
- `MODE=parity`: (a) clean check: exit 0, `N` equals `checked` of `tests/oracles/metric_family/parity-baseline.json`
  (`string(JSON)`), fixtures 7; (b) `--perturb c_major_song:pitch.range_semitones:1e-6`: exit 1, 1 mismatch, a defect
  line naming `c_major_song: pitch.range_semitones`; (c) `--perturb c_major_song:pitch.range_semitones:1e-12`: exit 0,
  0 mismatches; (d) `--flip-unknown c_major_song:pitch.range_semitones`: exit 1, 1 mismatch; (e) a missing work file
  (a dump deleted from a copy) gives exit 2. Prints `oracle metric family parity: 5/5 cases` on success.

### D3 `cmake/MidiGenesisOracles.cmake`

- `mg_add_oracle_target(<name> SOURCES ... [LIST <list>])`: `add_executable`, C++20, registers the target in the
  global property of `<list>` (default `oracles`).
- Deferred at end of configure: for each list, computes the configure-time link closure of each target
  (`LINK_LIBRARIES` and `INTERFACE_LINK_LIBRARIES` recursively, generator expressions stripped) and writes
  `${CMAKE_BINARY_DIR}/oracles/<list>.targets` with `file(GENERATE)`: one block per target with `target=`, `links=`,
  `includes=$<TARGET_PROPERTY:t,INCLUDE_DIRECTORIES>` (transitive usage requirements included), `sources=` (absolute
  paths) and `source_dir=`.
- Planted list `planted`: `mg_oracle_planted_link` (links `mg_core`) and `mg_oracle_planted_include` (product include
  directory), both `EXCLUDE_FROM_ALL`, source `tests/oracles/planted/planted_oracle.cpp`; never built.

### D4 Independence check `cmake/OracleIndependence.cmake` (cmake -P)

`-DLIST=<file> -DROOT=<source dir>`: fails (exit non-zero, one `oracle independence: <target>: <defect>` line per
defect) on an empty or missing list, any link item matching `^mg_` (or `midigenesis` library paths), any include
directory containing `include/midigenesis`, providing a `midigenesis/` subdirectory, or under `<ROOT>/src`, and any
oracle source or header (sources plus files in its directory) that includes `midigenesis/` or a `src/` path. Success
line: `oracle independence: <n> targets, 0 defects`.
`governance.oracle_independence` runs `tests/oracles/OracleIndependenceTest.cmake`: the real list must pass and
contain `mg_oracle_metric_family`; the planted list must fail with defects naming `mg_oracle_planted_link` + `mg_core`
and `mg_oracle_planted_include` + the include path; an empty list must fail. Success line
`oracle independence test: real list clean, 3/3 planted cases detected`.

### D5 Registration

`tests/oracles/CMakeLists.txt` includes the module, defines the targets and registers the three tests (outside any
`Python3_FOUND` block, so the oracle needs no Python). The old `oracle.metric_families` registration in
`tests/governance/CMakeLists.txt` is removed in the same commit as `tests/oracles/metric_family_oracle.py`.
The comment in `tests/tools/metric_tool.cpp` naming the Python file is updated (test tool, not product source).

## Files

- New: `cmake/MidiGenesisOracles.cmake`, `cmake/OracleIndependence.cmake`, `tests/oracles/metric_family/*.{h,cpp}`,
  `tests/oracles/metric_family/MetricFamilyOracle.cmake`, `tests/oracles/metric_family/parity-baseline.json`,
  `tests/oracles/OracleIndependenceTest.cmake`, `tests/oracles/planted/planted_oracle.cpp`.
- Changed: `tests/oracles/CMakeLists.txt`, `tests/governance/CMakeLists.txt`, `tests/tools/metric_tool.cpp` (comment).
- Deleted: `tests/oracles/metric_family_oracle.py`.
- Evidence: `.autonomy/evidence/MG-843/parity.md`, test-name diff, logs with sha256.

## Assumptions

- A1: No harness under `tests/scripts/` drives `metric_family_oracle.py` (scripts inventory and grep show none); the
  "fold in" duty is empty for this file.
- A2: The C++ oracle is written only from the Python oracle and its documented formulas; its author does not read
  `src/analysis` metric code (independence by construction, plus the mechanical check).
- A3: The recorded value count of the Python oracle on the current tree is the parity baseline
  (`parity-baseline.json`); a later deliberate change of the oracle's coverage updates that file in the same commit.
- A4: `src/analysis/*.cpp` fixture strings that cite `tests/oracles/metric_family_oracle.py` are product text; they
  stay unchanged here (no `src/` change) and are listed under Known issues.
- A5: The planted targets are `EXCLUDE_FROM_ALL` and are never built; only their configure-time properties are used.
- A6: Offline, 0 USD, no provider.

## Known issues

- K1: Product metric specs (`src/analysis/metric_*.cpp`, mirrored into `docs/metrics/metric-registry.json`) still name
  the deleted Python oracle path in their fixture text; a later product/doc feature should point them to
  `tests/oracles/metric_family/` (no `src/` change allowed here).
- K2 (analyze U1, MEDIUM): a failing product tool step makes the driver stop with a message naming the step
  (FR-010), but no planted automated case runs a failing tool; covered by review and by the unreadable-input case.

## Project Structure

### Documentation (this feature)

```text
specs/843-mg-843-independent-oracles-in-c-part-1-metric-families/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
cmake/MidiGenesisOracles.cmake, cmake/OracleIndependence.cmake
tests/oracles/CMakeLists.txt, tests/oracles/OracleIndependenceTest.cmake
tests/oracles/metric_family/ (oracle sources, driver, parity baseline)
tests/oracles/planted/planted_oracle.cpp
```

**Structure Decision**: test tooling only, under tests/oracles and cmake/; no product source change.

## Complexity Tracking

No constitution violations.
