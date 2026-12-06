# Implementation Plan: E41 metamorphic census of metrics, engines and analyzers (MG-798, pre-build)

**Branch**: `feat/mg-797-806-exp-prebuild3` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e41/analysis.py` implements E41's registered analysis for the R6-002 runner. It runs `studio
validity metamorphic` over every registered metric and every relation at 1,000 generated cases (seed 20261203,
counterexample files into the run folder) and the canary negative control, classifies every metric-relation pair
(held, violated, unchecked), reads the MG-715 engine, analyzer and export verdict tables with their sha256, and
reports the declared-pair census, per-relation and per-family counts, inapplicable reasons, shrunk counterexample
sizes, identity cases and the rule-of-three detectable rate. `tests/r6/e41/test_e41.py` (CTest `research.r6_e41`) runs
it on a simulated studio CLI and dry-runs the real entry bounded to a few cases. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: scripts/experiments/stats.py (`rule_of_three`, MG-721), the runner's `ctx.studio`
**Storage**: run folder (out/r6-dry or results/E-41): pairs.json, counterexamples/
**Testing**: CTest `research.r6_e41`, simulated studio CLI plus a bounded slot dry run
**Target Platform**: Windows x64; platform-neutral analysis
**Project Type**: registered experiment analysis + test
**Performance Goals**: measured 2026-12-06 on the slot build: 117 metrics x 9 relations = 1,053 pairs, 100 cases in
13 s, so 1,000 cases about 2-3 min; CTest under 300 s
**Constraints**: product only through `ctx.studio`; no network, no subprocess; never reads out/r6-holdout; 0 USD
**Scale/Scope**: analysis about 170 lines, test about 200 lines

## Registered analysis (E41, entry sha256 76e17d3c...8eec8)

- Weight check; no family; method `rule_of_three` (validated) for the detectable rate; fallback descriptive.
- Unit = metric-relation pair; primary: count and share of declared (`invariant`, `equivariant`) pairs that hold.
- Negative control: canary must be flagged, else void (not_estimable).
- Outcome: support when 0 violations (metrics and component verdicts) and the canary flagged; contrary otherwise;
  not_estimable when incomplete. No interval, no p.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry |
| II Offline, deterministic core | pass: no provider; fixed seed; core untouched |
| III Modular engines | pass: engine verdicts read, engines unchanged |
| IV Verified MIDI correctness | n/a: counterexample MIDI written by the product |
| V Test-first, evidence | pass: planted census in research.r6_e41 before the run of record |
| VI Honest quality claims | pass: check weight, moves no claim; unchecked pairs never passes; mismatches stated |
| VII Provenance, privacy | pass: declarations sha256 and verdict-file sha256 recorded |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e41/analysis.py
tests/r6/e41/test_e41.py
tests/r6/experiments.cmake                       # research.r6_e41
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e41/
tests/r6/end_user_paths/honesty-reasons.json     # test_e41.py under the experiment tests reason
```

## Divergence note (pre-build)

Open predecessor MG-769. Pass needs the frozen-build run (`run_experiment.py E41 --bin-root <evidence build>`) and its
committed result under docs/lab/engineering/rounds/round6/results/E-41/ (result.md, manifest.json, pairs.json).
