# Implementation Plan: Independent oracles in C++, part 3: statistics, ranking and small oracles

**Branch**: `feat/mg-863-oracles-part3` | **Date**: 2026-12-04 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/863-mg-863-independent-oracles-in-c-part-3-statistics-ranki/spec.md`
**Feature**: MG-863 (R6-287), theme T34 (portable C++ tooling), kind build, predecessors R6-267 (MG-843), R6-249, R6-250.

## Summary

Port the nine remaining Python oracles of `tests/oracles/` (calibration, ranking, study statistics, validity
statistics, song fit, reference song, math, Euclid, xoshiro) to one standalone C++20 program `mg_oracle_stats`
(sources under `tests/oracles/stats/`, plus the MG-843 JSON reader `tests/oracles/metric_family/json.cpp`) that uses
only the C++ standard library. Product data still comes from the existing product programs (`mg_core_tests`
`metric_tool`/`study_tool`/`validity_tool`, `midigenesis`); a CMake script driver runs them with `execute_process` and
the C++ oracle compares. The seven existing checks keep their names and pass expressions. The new
`governance.r6_oracle_stats_parity` proves the recorded case counts, the planted-defect detection and the reference
text of the small oracles. Each Python oracle is deleted in the commit that switches its registration, after
side-by-side parity is recorded in `.autonomy/evidence/MG-863/parity.md`.

## Technical Context

**Language/Version**: C++20 (MSVC, standard library only); CMake >= 3.25 script mode for drivers
**Primary Dependencies**: none (the oracle links nothing); product data from `mg_core_tests` and `midigenesis`
**Storage**: build-tree work directories `${CMAKE_BINARY_DIR}/tests/stats_oracle_*`
**Testing**: CTest (seven switched checks, `governance.oracle_independence`, `governance.r6_oracle_stats_parity`)
**Target Platform**: Windows x64 presets; the code itself is portable (no Windows-only headers or calls)
**Project Type**: test tooling (tests/ and docs only)
**Performance Goals**: each check within its existing CTest timeout; study about 105 and validity about 110 product runs
**Constraints**: independence (no `mg_*` link, no product include directory or header, no copied product code);
portable rule (no windows.h, COM, .NET, Win32, `cmd`, `powershell`); Qt-free; offline; no download; no `src/` change
**Scale/Scope**: 9 oracles in one target, 7 switched registrations, 1 new test

## Constitution Check

- I Native Windows toolchain: standard C++20 built by the existing presets. PASS
- II Offline, deterministic core: no network, provider or download; mg_core untouched and Qt-free. PASS
- III Modular engines: the oracle is a separate test program linked into nothing. PASS
- IV Verified MIDI correctness: the reference-song oracle keeps reading tempo and meter from the raw SMF bytes. PASS
- V Test-first: `governance.r6_oracle_stats_parity` and the independence requirement for the new target are written
  first and fail before the oracle exists; evidence logs with sha256 under `.autonomy/evidence/MG-863/`. PASS
- VI Honest quality: parity measured side by side; no claim beyond recorded counts; no listening claim. PASS
- VII Provenance and license: original code, port of the project's own MIT oracles; no attribution lines. PASS
- C++-first tooling (owner 2026-12-04): Python removed from these nine oracle paths. PASS

## Design

### D1 Oracle program `mg_oracle_stats` (tests/oracles/stats/)

Subcommands (contract: [contracts/oracle-cli.md](contracts/oracle-cli.md)):
- `plan <kind> <work> [options]` for kind `calibration`, `ranking`, `study`, `validity`, `song-fit`: writes
  `<work>/plan.txt` (one product step per line: `<output file or ->` TAB `<arg>` TAB ...; the driver prefixes the tool
  and program). `song-fit` takes `--lab <dir>` and `--only <song>` (one song, no probe; parity use only).
- `check <kind> <work> [--perturb <case>:<field>:<delta>] [song-fit: --lab <dir> --only <song>]`: reads the step outputs,
  recomputes, prints one defect line per mismatch and the Python oracle's summary line; exit 0/1/2.
- `reference-song <bundle>`: the MG-127 acceptance predicates; prints a JSON report, exit 0 or 1.
- `math`, `euclid <k,n> ...`, `xoshiro [seed]`: print the reference text exactly as the Python oracles did.

Modules: `pyrandom.h/.cpp` (Python `random.Random` emulation: MT19937 seeded by init_by_array, `random()` 53-bit,
`randint` via `getrandbits` rejection), `pyfmt.h/.cpp` (Python `repr` of floats via shortest `std::to_chars`, `round(x,
nd)` via fixed `to_chars` then `from_chars`, `%.Nf`), `stats.cpp` (calibration, ranking, study, validity), `songfit.cpp`
(the lab fit computation reimplemented from its documented definition plus the product comparison), `refsong.cpp`
(SMF, JSON and RIFF WAV reading), `small.cpp` (math, Euclid, xoshiro), `main.cpp` (dispatch, exit codes).
Datasets of study and validity: the Python oracles' fixed cases plus the seeded cases (seed 20261130) in the same call
order, so values and order are identical (FR-003).

### D2 Driver `tests/oracles/stats/StatsOracle.cmake` (cmake -P)

`-DORACLE=<exe> -DKIND=<kind> -DTOOL=<exe> [-DPROGRAM=<name>] -DWORK=<dir> [-DLAB=<dir>]`: clean WORK, run `plan`, run every
step with `execute_process` (per-step timeout; a failing step is fatal and named), then `check`; its output carries the
CTest pass expression. Shared step runner in `tests/oracles/stats/StatsSteps.cmake` (function `stats_oracle_run_steps`).

### D3 Parity test `tests/oracles/stats/StatsParity.cmake` (governance.r6_oracle_stats_parity)

Inputs: ORACLE, CORE (mg_core_tests), CLI (midigenesis), LAB, BUNDLE (CLI bundle), WORK, BASELINE
(`tests/oracles/stats/parity-baseline.json`). Cases:
1. calibration clean: exit 0, target count = baseline; planted `+1e-6` on a q50: exit 1, defect line; planted `+1e-12`:
   exit 0; missing output: exit 2 naming the file (all kinds share one output reader, so this case stands for every
   kind).
2. ranking clean count; planted front change: exit 1.
3. study clean count; planted p `+1e-6` on case 0: exit 1.
4. validity clean count; planted rho `+1e-6` on case 0: exit 1.
5. song fit on one song (`--only`): clean exit 0; planted fit `+0.05` on one track: exit 1 naming the track.
6. reference song: the real bundle passes; a copy with `musical_structure.json` bars changed to 159 fails naming the
   bar count.
7. math, Euclid (fixed argument list) and xoshiro (seeds 0, 1, 2026): output equals the baseline text.
8. none of the nine former Python oracle files exists under `tests/oracles/` (input ROOT).
Success line: `oracle stats parity: <n>/<n> cases`. Requires the `cli_bundle` fixture.

### D4 Registration

New file `tests/oracles/stats/Register.cmake`, included by one line from `tests/oracles/CMakeLists.txt` (kept apart
from the MG-861 blocks): `mg_add_oracle_target(mg_oracle_stats ...)` and the eight registrations (seven switched names,
same pass expressions and timeouts, plus the parity test), all outside `Python3_FOUND`. The old registrations in
`tests/governance/CMakeLists.txt`, `tests/mgl/CMakeLists.txt` and `tests/oracles/CMakeLists.txt` are removed in the
commits that delete their Python files. `tests/oracles/OracleIndependenceTest.cmake` also requires
`mg_oracle_stats` in the real list.

### D5 Documentation touch-ups

`docs/metrics/calibration.md`, `docs/metrics/ranking.md`, `docs/lab/engineering/protocol/human-study/README.md` and the
comment of `tests/unit/test_math.cpp` name the C++ oracle instead of the Python file.

## Traceability

| Acceptance | Named test | Evidence |
|---|---|---|
| US1-1 counts, 0 mismatches | the four `oracle.*` statistics checks; `governance.r6_oracle_stats_parity` (case 1-4) | parity.md, ctest logs |
| US1-2 same datasets | `governance.r6_oracle_stats_parity` (recorded counts) | parity.md dataset listing diff |
| US1-3 side by side | - | parity.md (Python and C++ logs, sha256) |
| US1-4/5/6 planted, within tolerance, missing | `governance.r6_oracle_stats_parity` (cases 1-4) | parity.md planted rows |
| US2-1/2 song fit | `oracle.song_fit`; parity case 5 | parity.md |
| US2-3 reference song | `e2e.reference_song`; parity case 6 | parity.md |
| US2-4/5 xoshiro, math, Euclid | `oracle.rng_reference`; parity case 7 | parity.md |
| US3-1 independence | `governance.oracle_independence` | ctest log |
| US3-2 name list | - | ctest-names.diff |
| US3-3/4 deletion, no .py | parity case 8 | git show of the switch commits, `ls tests/oracles` |

## Files

- New: `tests/oracles/stats/{main.cpp,pyrandom.h,pyrandom.cpp,pyfmt.h,pyfmt.cpp,stats.h,stats.cpp,songfit.cpp,refsong.cpp,small.cpp,StatsOracle.cmake,StatsSteps.cmake,StatsParity.cmake,Register.cmake,parity-baseline.json}`
- Changed: `tests/oracles/CMakeLists.txt`, `tests/oracles/OracleIndependenceTest.cmake`, `tests/governance/CMakeLists.txt`, `tests/mgl/CMakeLists.txt`, the docs of D5
- Deleted: the nine `.py` files of `tests/oracles/`
- Evidence: `.autonomy/evidence/MG-863/` (parity.md, logs, ctest name diff, named and full Release runs)

## Data and fixtures

The existing oracle cases: the product tools' built-in calibration and synthetic ranking sets, the Python oracles'
fixed and seeded datasets, the eight lab songs and the 160-bar probe, the CLI reference bundle (`cli_bundle` fixture).

## Assumptions

- No `tests/scripts/` harness drives these oracles (inventory and repository search); nothing to fold in.
- `docs/lab/songs/fit.py` stays as a research file; the oracle reimplements its documented computation and does not run it.
- Python's `random` call sequence (MT19937, init_by_array, `_randbelow` by `getrandbits`) is stable in the Python used to
  record the parity (3.12); the C++ datasets are compared with a Python listing in the evidence.
- Product fixture strings in `src/` that name the old file paths stay (no `src/` change).
- The oracle reuses the MG-843 JSON reader source (`tests/oracles/metric_family/json.cpp`): oracle code shared between
  oracles is allowed; independence concerns the product only.

## Known issues

- Analyze I1 (LOW): the contract abbreviates `--perturb <case>:<field>:<delta>` as `C:F:D`; same meaning.

- Product metric descriptions (`src/analysis/*`, `docs/metrics/metric-registry.json`) still cite the removed
  `tests/oracles/*.py` paths; a later documentation pass with a product change updates them.
