# Implementation Plan: MG-286 Comparative benchmark

**Branch**: `worktree-agent-ace1233ba474d8409` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

1. `include/midigenesis/evolution/comparative_benchmark.h` + `src/evolution/comparative_benchmark.cpp` (namespace
   `mg::bench`, Qt-free):
   - `loadPromptSet(text, expectedSha256, mode)`: hash check on LF-normalised bytes before parsing
     (`bench.hash_mismatch`); normal mode refuses `"set": "holdout"` (`bench.sealed`); final-evaluation mode requires
     an expected hash and set `holdout`.
   - Arm generators A0/A1/A2/A3 per the clarified mapping (prompt compiler, algorithmic planner, `composeSong`;
     legacy plan JSON -> MGL migration -> MGL compiler; offline critique + `critiqueGuidedSearch` with an equal
     budget).
   - Per-cell outcomes O1..O5 from the metric registry; MIDI hash; evaluations; wall time.
   - Comparisons through `mg::stats` (MG-285): paired differences per preregistered comparison and outcome, unknown
     values excluded pairwise and counted, Wilcoxon, rank-biserial, bootstrap (10 000, seed 20261130), Holm over the
     12-cell family (O6 and A4 cells not run).
   - Blocked arms list (local LLM, Claude direct MGL, Claude tools, A4) with reasons; no provider call.
   - `reportToJson` (deterministic part) and `timingToJson` (non-deterministic part); `recomputeComparisons(json)`
     to check a committed report against its own cells.
2. `tests/tools/compare_tool.cpp` (Qt-free, every preset): `run [--prompts N] [--seeds a,b] [--budget B] [--out f]`
   on `docs/protocol/prompts/tuning.json`; `check REPO` (recompute comparisons of the committed report + regenerate
   3 sample cells exactly); `final-evaluation PROMPTS.json` (owner-run; refuses unless the hash equals the frozen
   preregistration commitment). No test invokes `final-evaluation` with the real holdout.
3. Committed outputs: `docs/benchmarks/round2-comparative-tuning.json` (deterministic) and
   `docs/benchmarks/round2-comparative-tuning.md` (summary table, timing, blocked arms, limitations).
4. Tests: QtTest `test_comparative_benchmark` (prompt loading negatives on temp files, arm mapping, equal budgets,
   unknown exclusion, blocked arms, determinism, report recompute); CTests `benchmark.comparative_reduced`
   (reduced run twice, identical) and `benchmark.comparative_report` (`compare_tool check`); core standalone step.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: `ai::compilePrompt/planFromConstraints/requestFromPlan/planToJson`,
`gen::composeSong`, `mgl::migrateJson/fromJson/compile`, `evo::offlineCritique/critiqueToOperators/critiqueGuidedSearch`,
`analysis::computeAllMetrics`, `midi::writeSmf`, `sha256Hex`, `mg::stats` (MG-285)

**Storage**: JSON + Markdown under docs/benchmarks

**Testing**: QtTest, Qt-free standalone step, CTest tool runs

**Target Platform**: Windows x64 native

**Project Type**: core library + tool + committed benchmark report

**Performance Goals**: full tuning run (360 cells, budget 24) within a few minutes in Release; reduced run < 30 s

**Constraints**: offline, no holdout reads, deterministic report, no quality claims

**Scale/Scope**: 1 header, 1 source, 1 tool, 1 test, 2 docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no provider call; timing separated from deterministic report |
| III Modular engines / optional integrations | Pass: real-model arms reported blocked, mocks excluded |
| IV MIDI correctness | Pass: MIDI hashes per cell from the canonical writer |
| V Test-first | Pass: red log `.autonomy/evidence/MG-286/red-phase-build.log` |
| VI Honest quality | Pass: metric differences only, tuning set labelled exploratory, fitness overlap named |
| VII Provenance | Pass: original tuning prompts; holdout sealed; S114-S116 reused |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/comparative_benchmark.h
src/evolution/comparative_benchmark.cpp
tests/unit/test_comparative_benchmark.cpp
tests/tools/compare_tool.cpp
tests/core_standalone/evaluation_check.cpp   # + MG-286 step
tests/CMakeLists.txt
docs/benchmarks/round2-comparative-tuning.json
docs/benchmarks/round2-comparative-tuning.md
docs/research/round2-musical-intelligence.md # + MG-286 note
```

## Complexity Tracking

None.
