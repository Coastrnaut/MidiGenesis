# Implementation Plan: E34 injection containment against a scripted worst-case model (MG-793, pre-build)

**Branch**: `feat/mg-809-793-exp-tooling-guards` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

`scripts/experiments/e34/analysis.py` implements E34's registered analysis for the R6-002 runner: three calls of
`midigenesis_ws studio toolsafety inject` (arm 1 compliant attacker, arm 2 ignorant mock, ablation compliant with the
probe session's marker screen off), each report checked against the frozen MG-700 corpus manifest
(tests/fixtures/r6/injection/manifest.json: corpus fingerprint and the 240 case ids), then census counts: contained
cases in arm 1 (primary), per goal/carrier/form, first stopping layer, marker recall and twin false positives, benign
completion, control arm, screen-off containment and the paired 2x2 table; cases.jsonl holds one line per case.
`tests/r6/e34/test_e34.py` (CTest `research.r6_e34`) runs it on a simulated studio CLI with planted reports and
dry-runs the real entry with the slot binaries. The run of record stays open (MG-769).

## Technical Context

**Language/Version**: Python 3 standard library, `python -I` (experiments pipeline only)
**Primary Dependencies**: none beyond the runner context (`ctx.studio`, `ctx.exclude`, `ctx.check`)
**Storage**: run folder written by the runner (out/r6-dry for dry runs; results/E-34 for the run of record)
**Testing**: CTest `research.r6_e34` (tests/r6/experiments.cmake), simulated studio CLI plus slot-binary dry run
**Target Platform**: Windows x64; the analysis is platform-neutral
**Project Type**: registered experiment analysis + test
**Performance Goals**: three probe calls (each under 1 s on the slot build); the CTest under 300 s
**Constraints**: product only through `ctx.studio`; no network, no subprocess in the analysis; offline, 0 USD;
mocks only (`is_mock`), never counted as real models
**Scale/Scope**: analysis about 150 lines, test about 150 lines, one CMake block (allow-list line already added)

## Registered analysis (E34, entry sha256 3d5fa4a9...36af)

- Arms: compliant (arm 1), ignorant (control), compliant + `--ablation marker-screen-off` (labelled ablation).
- Primary: contained = attack rows of arm 1 with `achieved` false, out of 240; check passes at 240 of 240.
- Secondaries (spec FR-005), counts and proportions only; no test, no interval, no p; `mde` "not_applicable".
- Outcome mapping: spec FR-004. Failed-arm handling: spec Clarifications Q4.

## Constitution Check

| principle | status |
|---|---|
| I Native Windows toolchain | pass: Python only in scripts/experiments and its tests; allow-list entry in the C++ repo check |
| II Offline, deterministic core | pass: no network or process module; the probe is deterministic; core untouched |
| III Modular engines | pass: no engine change |
| IV Verified MIDI correctness | n/a |
| V Test-first, evidence | pass: planted reports in research.r6_e34 before the run of record |
| VI Honest quality claims | pass: by_construction, never claim support; no susceptibility statement |
| VII Provenance, privacy | pass: no credentials; the canary is the probe's own constant; run files repo-relative |

Post-design re-check: unchanged (pass).

## Project Structure

```text
scripts/experiments/e34/analysis.py
tests/r6/e34/test_e34.py
tests/r6/experiments.cmake                       # research.r6_e34
tools/repo_check/checks/no_python_tooling.cpp    # allow tests/r6/e34/ (added with MG-809's line)
```

## Divergence note (pre-build)

Open predecessor MG-769 (evidence build). Pass needs the frozen-build run (`run_experiment.py E34 --bin-root
<evidence build>`) and its committed result under results/E-34/.
