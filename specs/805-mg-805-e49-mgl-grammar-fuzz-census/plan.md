# Implementation Plan: E49 MGL grammar-fuzz census (MG-805, pre-build)

**Branch**: `feat/mg-797-806-exp-prebuild3` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e49/analysis.py` implements E49's registered analysis for the R6-002 runner. It checks the studio
catalog for `mgl fuzz` and `mgl roundtrip`, runs the grammar arm (valid derivations plus the campaign's invalid
mutants) and the uniform ablation as successive `studio mgl fuzz` calls with seeds 20261203, 20261204, ... until each
arm has 20,000 cases, the bytes baseline as one call per seed document with 20,000 cases split over the documents,
and `studio mgl roundtrip` on every seed document. Findings are classified into the support predicate's classes;
the result is the bounded-failure rate of arms 1-3 with the rule-of-three bound, round-trip property rates and the
per-arm secondaries. `tests/r6/e49/test_e49.py` (CTest `research.r6_e49`) runs it on a simulated studio CLI with
planted faults and dry-runs the real entry with the slot binaries bounded to small case counts. The run of record
stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (`rule_of_three`, MG-721), the runner's `ctx.studio`
**Storage**: run folder written by the runner (out/r6-dry for dry runs; results/E-49 for the run of record)
**Testing**: CTest `research.r6_e49` (tests/r6/experiments.cmake), simulated studio CLI plus a bounded slot dry run
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: CTest under 300 s; the registered run about 500 fuzz calls (a grammar call of 5000 requested
cases returns about 100 cases in under 1 s on the slot build, measured 2026-12-06)
**Constraints**: product only through `ctx.studio`; no network, no subprocess in the analysis; never reads
out/r6-holdout; offline, 0 USD
**Scale/Scope**: analysis about 200 lines, test about 200 lines, one CMake block, one allow-list line

## Registered analysis (E49, entry sha256 04b59980...628d35)

- Arms: (1) grammar coverage derivations and (2) the campaign's invalid-by-construction mutants (`--mode grammar`),
  (3) MG-166 byte mutants (`--mode bytes`, matched 20,000 cases), (4) uniform expansion (`--mode uniform`, ablation).
  Seeds from the 20261203 family; seed documents: 24 R6-004 songs plus the committed Round 5 MGL.
- Primary: bounded-failure rate over arm 1-3 cases (no `exception`, `timeout`, `unbounded`, `unsanitized` finding),
  count and proportion; rule-of-three bound 3 / n when no failure occurs (a bound for the declared generators).
- Support predicate: crashes == 0 and timeouts == 0 and rejected_grammar_sentences == 0 and
  non_idempotent_formats == 0 (spec FR-003 mapping).
- Secondaries: valid/invalid split, coverage, findings by kind and stage, distinct findings per arm, expectation
  misses, round-trip property rates P1..P5; unmeasurable ones `not_estimable` with reasons (spec FR-006).
- Census: no interval, no test, no p. Stopping rule: fixed case counts; an arm that cannot reach its count within
  MAX_CALLS calls, or an excluded call, makes the census incomplete (`not_estimable`), never a pass.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; fixed seeds; core untouched |
| III Modular engines | n/a: no engine change |
| IV Verified MIDI correctness | n/a: MGL text only |
| V Test-first, evidence | pass: planted outcomes in research.r6_e49 before the run of record |
| VI Honest quality claims | pass: census counts and a stated bound only; unmeasurable secondaries named |
| VII Provenance, privacy | pass: run files use repo-relative paths (runner `ctx.short`) |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e49/analysis.py
tests/r6/e49/test_e49.py
tests/r6/experiments.cmake                       # research.r6_e49
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e49/
tests/r6/end_user_paths/honesty-reasons.json     # only if the honesty checker asks for the new test
```

## Divergence note (pre-build)

Open predecessor MG-769 (evidence build). Pass needs the frozen-build run (`run_experiment.py E49 --bin-root
<evidence build>`) and its committed result under docs/lab/engineering/rounds/round6/results/E-49/ with
counterexamples/. MG-721 (`rule_of_three`) is merged on main, record pending; the analysis uses it as is.
