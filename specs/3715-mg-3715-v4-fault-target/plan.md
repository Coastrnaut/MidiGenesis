# Implementation Plan: MG-3715 v4 per-title pass check

**Branch**: `feat/mg-3715-v4-fault-target` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

- **Core** (`analysis/v4_target`, Qt-free, mg_core): rules readers (G and F), the term score and composite, song
  loading (chart or MIDI), the seven v1-to-v4 guards, the located fault detectors (pluggable, rule-defined, used as no-rise
  guards), and the report JSON (`mg.target.check/1`, `mg.target.score/1`).
- **CLI**: a new `midigenesis target` command with two subcommands, `target check V1 V4` and `target score FILE`.
- **Rules**: synthetic defaults `resources/target/g-synthetic.json` and `resources/target/f-synthetic.json`, labelled
  synthetic, listed in `resources/MANIFEST.json`.
- **Acceptance step**: accept.py gains `--target-rules FILE` (plus `--target-fault-rules`, `--target-plan`), which
  runs `target check` on O and the final chart in `main()`, outside `accept()` and `verdict()`, so the rule code
  hashes stay unchanged (as MG-3686 did). Without the switch nothing changes.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang); accept.py (experiment Python) as a thin caller.
**Primary Dependencies**: `mg::chart::compileChart`, `toComposition`, `checkChart` (chart reading and diagnostics);
`midi::openSong` and `theory::completeOpenedSong` (the MIDI reading `analyze` uses); `analysis::registryReport` and
`analysis::computeMetricsLegacyV1` (the `analyze --all` values); `theory::instrumentInSong` (catalogued ranges, picks
up MG-3712 rows when they land); the core JSON and sha256 helpers.
**Storage**: none; the report goes to stdout or `--out` (refused when the file exists).
**Testing**: core program `tests/analysis/v4_target_check.cpp` with cases registered as `analysis.fault_<case>`
(in-memory planted songs); CLI script `tests/cli/fault_check.cmake` registered as `cli.fault_check` (planted chart
fixtures in `tests/fixtures/target/`, exit codes, byte identity, the synthetic rules files); accept.py's switch
through a case in the same CMake script using `cli.fault_check_accept` only when the experiment Python is configured.
**Target Platform**: Windows primary; Linux and macOS through the same code.
**Project Type**: CLI plus core library.
**Performance Goals**: one title under 10 s (SC-007): two song loads, two metric passes, linear guards.
**Constraints**: Qt-free and network-free core; no corpus read at check time; deterministic output (sorted keys,
fixed number formatting from the core JSON writer).
**Scale/Scope**: one module (~900 lines), one CLI file (~200 lines), two rules files, two tests, one accept.py switch.

## Constitution Check

- Principle II (offline, deterministic, Qt-free core): pass. src/analysis is in mg_core; no network, no Qt.
- Principle V (proportionate verification): pass. Planted cases per rule; the gate runs them.
- Principle VI (honest quality): pass. The rules files are labelled synthetic; G and F are estimates, never listening.
- Lakh rule (CLAUDE.md 2026-12-18): pass. No dataset is read; percentiles arrive only as a rules file. G's
  "rise to P75" is research's proposal; whether it may become a target is the owner's amendment (round 9), and the
  shipped file is synthetic. The check itself only reads the file it is given.
- Python rule: pass. accept.py only calls the product command and copies its result.

## Research decisions

See [research.md](research.md) (R1-R8).

## Project structure

```text
include/midigenesis/analysis/v4_target.h     new
src/analysis/v4_target.cpp                   new (rules, scores, guards, report)
src/analysis/v4_target_faults.cpp            new (fault detectors)
src/cli/target_cli.cpp                       new (target check | score)
src/cli/main.cpp                             dispatch + usage line
src/CMakeLists.txt                           sources
resources/target/g-synthetic.json            new
resources/target/f-synthetic.json            new
resources/MANIFEST.json                      two rows
tests/analysis/v4_target_check.cpp           new (analysis.fault_*)
tests/analysis/CMakeLists.txt                registration
tests/cli/fault_check.cmake                  new (cli.fault_check)
tests/fixtures/target/*.mgchart, *.json      new planted fixtures
tests/cli/CMakeLists.txt                     registration
scripts/experiments/review/accept.py         --target-rules (opt-in)
docs/cli/README.md                           section (if the CLI reference requires it)
```

## Phase 0/1 artifacts

[research.md](research.md), [data-model.md](data-model.md), [contracts/target.md](contracts/target.md),
[quickstart.md](quickstart.md). Constitution re-check after design: unchanged, pass.
