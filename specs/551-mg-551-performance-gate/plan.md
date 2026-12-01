# Implementation Plan: MG-551 Performance gate

**Branch**: `551-mg-551-performance-gate` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

`docs/round3/performance/gate-manifest.json` lists every gated metric (id, report kind, selector, unit, baseline
value from the recorded reports, allowance, optional section 7 target). `scripts/run-performance-gate.ps1` runs the
benchmarks with fixed arguments from the Release build into `.autonomy/evidence/MG-551/run-<UTC>/` (commands, revision,
exit codes, logs) and then `scripts/performance_gate.py`, which extracts the metrics from the run's reports, compares
them with the baselines (regression rule), evaluates the section 7 targets "on this host", lists missing metrics, host
differences and blockers, and writes `gate.json` + `gate.md`. A checker mode validates a gate summary (host metadata,
every manifest metric present, target claims carry values) and has fixtures. CTest runs the fixture selftest and the
check of the recorded gate run.

## Technical Context

**Language/Version**: Python 3 (gate, checker), PowerShell 5.1 (runner); no new C++
**Inputs**: reports of studio_baseline (MG-542), frame_budget_bench (MG-544), interaction_latency_bench (MG-545 v2),
workspace_scale_bench (MG-546), memory_budget_bench (MG-548), startup_resume_bench (MG-550); stress_fixture_tool measure
(MG-543) as a log; core.jobs_standalone / test_render_fallback outputs (MG-547/549) as pass/fail with their printed
numbers
**Testing**: `perf.performance_gate_checker` (fixtures), `perf.performance_gate_record` (recorded run)

## Constitution Check

| Principle | Status |
|---|---|
| V Test-first | Pass (fixtures + red phase) |
| VI Honest | Pass (values per host; this host not a reference host; misses and blockers listed) |
| II Core Qt-free | n/a (no C++) |

## Design

- Regression rule: time metrics regress when fresh > baseline x 1.5 + 5 ms; memory when fresh > baseline x 1.25 +
  16 MiB; a loaded host (load > 0.5 before or after) labels the comparison; a different CPU/memory labels it "different
  host" and does not count as a regression.
- Targets: notes100k raster scroll/zoom/overlay frame p95 vs 16.7 / 33 ms (frame budget); notes100k click/drag/commit/
  store_ui_block p95 vs 100 ms (interaction); each "met on this host" / "missed on this host".
- Blockers: no reference host; hardware GPU/RDP/RemoteFX owner-pending; notes1m release and zoom misses; notes100k zoom.
- Runner modes: `-Quick` (smaller counts, for a fast reproduction check) and full (recorded arguments).

## Project Structure

```text
docs/round3/performance/gate-manifest.json, docs/round3/performance/gate.md (summary of the recorded run)
scripts/run-performance-gate.ps1, scripts/performance_gate.py
tests/fixtures/perf/performance_gate_*.json, tests/performance.cmake
docs/round3/research/performance-gate.md, .autonomy/evidence/MG-551/
```
