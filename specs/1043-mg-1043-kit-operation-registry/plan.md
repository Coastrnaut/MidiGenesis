# Implementation Plan: Kit operation registry, modes and paired plan (MG-1043)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1043-mg-1043-kit-operation-registry/spec.md`

## Summary

Add the KIT-02 slice to `mg_evidence`: a native, versioned operation registry; `kit operations` (catalog export),
`kit plan` (attempt ids, pairing and the seeded per-brief arm order of FB-011), `kit run` (modes with a counting
transport spy, refusal of paid/local modes until X06, environment preflight, atomic artifacts, resume), `kit parity`
(result contract against an approved-difference list) and `kit overhead` (process and layer counts). First operations:
`generate_strategy/1`, `null_base/1`, `cli_export/1`. Pipelined: implement after MG-1042 is implemented.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: mg_core (`GeneratorRegistry::builtin().run`, `RandomStream`, SMF writer); mg_evidence_lib
(command table, JSON, sha256, `atomicWrite`, journal append and pause hooks `installPauseHook` in journal.h, bounded
child process helper proc.h used by mg_evidence_poll); MG-1042 kit reader.

**Storage**: run folder: `plan.json` copy, `attempts.jsonl`, `artifacts/`, `result.json`; never `out/` in tests.

**Testing**: CTest `cmake -P` drivers under `tests/evidence/kit/` (labels `evidence`); a planted child executable
target `mg_kit_fake_child` (test-only, Qt-free) for timeout, exit code and marker-file cases; an independent order
oracle in the driver (CMake `math` implementation of SplitMix64 + Fisher-Yates) to confirm the golden.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands (research tooling, never installed).

**Performance Goals**: none (counts only; no timing).

**Constraints**: Qt-free and network-free (the transport seam has no network implementation); paid and local modes
refused; RC1 runner files unchanged; dev fixtures only.

**Scale/Scope**: about 1,300 lines of C++ in 5 files under `tools/evidence/kit/ops/` and `tools/evidence/kit/run/`,
one test helper target, about 25 fixtures.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | existing presets; standard C++; process helper already portable | pass |
| II Offline, deterministic | spy-only transport; seeded order and substreams; no clock in outputs | pass |
| III Modular, safe | registry is a fixed table of native functions; no script, DSL or workflow engine | pass |
| IV MIDI correctness | generation through the existing registry and SMF writer; goldens by sha256 | pass |
| V Test-first evidence | every FR/SC has a planted case; order golden confirmed by an independent oracle | pass |
| VI Honest quality | `mock` labelled; failures kept; status never `ok` with a failure | pass |
| VII Privacy | stderr lines redacted; no credentials; paid refused | pass |

Post-design re-check: pass.

## Project Structure

### Documentation

```text
specs/1043-mg-1043-kit-operation-registry/
├── plan.md, research.md, data-model.md, quickstart.md, contracts/cli.md, checklists/, tasks.md
```

### Source Code

```text
tools/evidence/kit/ops/registry.h/.cpp     operation descriptors, registry table, transport seam + spy
tools/evidence/kit/ops/operations.cpp      generate_strategy/1, null_base/1, cli_export/1
tools/evidence/kit/run/plan.cpp            mg.kit.order/1, kit plan
tools/evidence/kit/run/run.cpp             kit run (modes, environment preflight, attempts.jsonl, resume)
tools/evidence/kit/run/report.cpp          kit parity, kit overhead, kit operations
tools/evidence/CMakeLists.txt              +5 sources (S9 block after MG-1042)
tests/evidence/kit/fake_child/fake_child.cpp  mg_kit_fake_child (test target: sleep, exit N, marker, write outside)
tests/evidence/kit/run.cmake               driver, modes below
tests/evidence/kit/{plans,env,old_runner,briefs}/  planted fixtures
tests/evidence/CMakeLists.txt              +1 block (evidence.r8_kit_ops_*)
```

**Structure Decision**: subfolders of `tools/evidence/kit/` owned by G10; RC1 runner sources untouched; the kit
reuses proc.h and journal.h rather than copying them.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_ops_plan` | FR-003, FR-003a, FR-004, FR-005, SC-001 |
| `evidence.r8_kit_ops_modes` | FR-006, FR-007, FR-008, SC-002 |
| `evidence.r8_kit_ops_env` | FR-009, SC-003 |
| `evidence.r8_kit_ops_generate` | FR-010, FR-010a, FR-011, SC-004 |
| `evidence.r8_kit_ops_child` | FR-012, SC-005 |
| `evidence.r8_kit_ops_parity` | FR-013, SC-006 |
| `evidence.r8_kit_ops_cancel` | FR-014, SC-006 |
| `evidence.r8_kit_ops_overhead` | FR-015, SC-007 |
| `evidence.r8_kit_ops_catalog` | FR-001, FR-002, FR-018 |

## Complexity Tracking

None.

## Divergence notes (implement, 2026-12-10)

- MG-1042's reader interface: kit ids are lower-case simple ids, so the eight study arms are `b, c, a, r0, s, w,
  s-nolock, d` (not B, C, A, R0, S, W, S-nolock, D). MG-1042's `Catalogs` gained `briefSetHash(id, version)` so
  `kit plan` can check the briefs file against the catalog; the reader is otherwise used unchanged.
- The plan also copies the validated definition and the briefs array, so `kit run` opens only the plan
  (the open-file trace of a run lists one file). `brief_seed` is a decimal string, since it is a 64-bit unsigned value.
- JSON objects are written with sorted keys (the canonical writer of mg_evidence), so the result's field order is the
  sorted order, not the order listed in data-model.md; `kit parity` compares the sorted orders of both documents.
  Result and journal lines carry a few extra fields beyond data-model.md: `checks` (result, for `kit overhead`),
  `label` (`mock` or `native`), `processes_started` and, for a child, `exit_code` (journal lines).
- The journal line after an artifact rename is the attempt's terminal `ok` line holding the artifact (no separate
  `artifact_written` line); a kill between the `.part` write and that line leaves a `started` attempt that resume
  records `failed` (`interrupted`) after removing the `.part` file.
- Environment pins are made inside the env test from the run's own `environment.actual` with one field changed,
  instead of eight fixture files, so the pins never go stale when the build id changes.
- The old-runner parity input is a copy of the planted runner fixture `tests/evidence/runner/runs/d_clean/result.json`
  (no `mg_evidence run` capture, which needs a studio binary and an entry); its 45 shape differences are listed with a
  reason in `old_runner/approved.json` for the lead's review. The overhead old counts are hand-written (`old-run.json`).
- The planted generate failure is brief 1's `null_base` (its `base_notes` is not a list); its position in run order
  follows that brief's seeded arm order rather than a fixed k=3.
- The CMake order oracle holds 64-bit values as four 16-bit limbs (not two 32-bit halves), so every product stays
  below 2^40 in CMake's signed 64-bit `math`.
