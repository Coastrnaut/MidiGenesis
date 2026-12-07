# Implementation Plan: Migrate E29 loop vs best-of-N to the CLI with its equivalence proof

**Branch**: `feat/mg-930-934-migration-wave1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/933-mg-933-migrate-e29-to-cli/spec.md`

## Summary

E29's 501-line analysis.py becomes a step list of about 110 lines. The Python keeps the binary check, the cell loop
(brief x seed x arm, fresh workspace per run), the exit-code branching that classifies a run as ok, excluded or
refused, the O singles loop that stops at the first failure, the L24 trace runs, the rerun census cells, the
recorded-plan stratum runs (record selection through corpus.py) and the song export. After each `auto log` it adds the
declared `auto log --trace --trace-budget B` call. It writes steps.json (one entry per run: brief, seed, arm, tag,
status, and the MG-909 call numbers of its run, log, trace, curve and export calls) and calls `mg_evidence entry
analyze --entry E29` once at the end. The C++ reads the recorded log, trace and curve envelopes and computes every run
file and the result.

## Technical Context

**Language/Version**: C++20 (MSVC), Python 3.12 step list
**Primary Dependencies**: shared entry command (MG-930 D1-D9), MG-922 trace core (`auto log --trace`, Qt-free), mg_core
statistics (MG-899 Wilcoxon/sign/HL, MG-900 McNemar exact, MG-902 percentile bootstrap, `mde`/`power_wilcoxon`),
MG-909 recording, MG-907 equiv
**Storage**: run folder (listing, recorded stdout, steps.json, traces.jsonl, anytime-curves.json, stop-rules.json,
objective-seam-ids.json, repair-vs-resample.json, raw table, songs/, result.json)
**Testing**: `research.r7_equiv_e29`, `research.r6_e29` (load path only)
**Target Platform**: Windows x64; portable C++
**Project Type**: CLI tooling plus experiment script
**Performance Goals**: a dry run of 3 development briefs x 2 seeds within 900 s
**Constraints**: D, S, P inputs only; byte-identical run files; Qt-free; offline engines only
**Scale/Scope**: about 110 Python lines, about 650 C++ lines (e29.cpp)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | pass |
| II Offline, deterministic | pass: offline provider only; seeded bootstrap through the stats port; no network |
| III Modular | pass: mg_evidence links mg_core; the trace core is Qt-free (MG-922) |
| IV MIDI correctness | pass: songs exported by the studio, never read by the analysis |
| V Evidence | pass: three pinned tests, refusals, equivalence report e29.md |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/entries/e29.cpp                  # constants, run records from log/trace/curve, run files, statistics
scripts/experiments/e29/analysis.py             # step list
tests/evidence/entries/e29/                     # dev captures (log, trace, curve), planted envelopes
tests/evidence/entries/test_entries.cpp         # E29 cases (pins, refusals, describe, overrides, trace cross-check)
tests/r6/e29/test_e29.py                        # load path only
docs/lab/engineering/rounds/round7/equivalence/e29.md
```

**Structure Decision**: as MG-930/931/932.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| One extra read-only `auto log --trace` call per run | O10 keeps today's `auto log` file byte-identical; the trace adds fields | adding `--trace` to the old call would change its argv and its recorded file |
