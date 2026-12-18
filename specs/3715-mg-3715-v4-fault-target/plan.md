# Implementation Plan: MG-3715 v4 per-title pass check

**Branch**: `feat/mg-3715-v4-fault-target` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

Owner decisions 270 and 271, frozen definition "CHART v2" (sha256 83210b00df0e9850e4e87448294e5535be8675d756a22f6fb9a64b70a57bf515 with amendment 3, attempt 2; amendment 1 at 541ce0f6..., sections 1-6 as eb471d31...): CHART = GATE × GRADED, GRADED = mean of six equal-weight families (each the mean of its graded terms, a score under 0.5 counts as 0); genre-character and unstable terms are parent-relative P5/P95 gates (amendment 3: inside stays inside, outside may not move further out; a single song only reports them), files without a section map use 8-bar blocks for the note-count guard, and role `removed` terms are listed but not scored; PASS = CHART ≥ threshold (0.90).
- **Core** (`analysis/v4_target`, Qt-free, mg_core): the rules reader (`mg.target.chart/1`), the term score, song
  loading (chart or MIDI), note matching, the six families, the 0.5 floor, the eleven gate reasons, the located fault families (pluggable, rule-defined,
  gate-only), and the report JSON (`mg.target.check/1`, `mg.target.score/1`).
- **CLI**: a new `midigenesis target` command, `target check V1 V4` and `target score FILE`.
- **Rules**: one file per genre; synthetic defaults `resources/target/chart-synthetic-rnb.json` and
  `chart-synthetic-metal.json` (aliases funk and industrial), labelled synthetic, in `resources/MANIFEST.json`. No genre data in code (owner: every genre).
- **Acceptance step**: accept.py gains `--target-rules FILE` (with `--target-plan`, `--target-hook-check`), which runs
  `target check` on O and the final chart in `main()`, outside `accept()` and `verdict()`, so the rule code hashes (not accept.py's own file hash) stay
  unchanged (as MG-3686 did). Without the switch nothing changes.
- **MG-3706 coordination**: the range code (src/analysis/range_*, branch feat/mg-3706-3707-cross-genre-chart) has a
  different one-sided score shape (bound and width), its own declaration, statistics and gate-record machinery, and is
  unmerged. Merging the graded kind into it would collide with that 1000-line unit, so this feature keeps its own files
  and a small schema that the range code can read later.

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
**Scale/Scope**: one module (~900 lines), one CLI file (~200 lines), one rules file, two tests, one accept.py switch.

## Constitution Check

- Principle II (offline, deterministic, Qt-free core): pass. src/analysis is in mg_core; no network, no Qt.
- Principle V (proportionate verification): pass. Planted cases per rule; the gate runs them.
- Principle VI (honest quality): pass. The rules file is labelled synthetic; CHART is an estimate, never listening.
- Lakh rule (CLAUDE.md 2026-12-18): pass. No dataset is read; percentiles arrive only as a rules file. G's
  rise to P75 is owner decision 271; whether the CHART may be optimised against is decided outside this check (the
  Lakh rule's gameability check). The check itself only reads the file it is given.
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
resources/target/chart-synthetic-*.json      new (two genres)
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
