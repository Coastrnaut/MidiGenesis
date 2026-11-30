# Implementation Plan: MG-218 Agent coordination

**Branch**: `worktree-agent-ac14d72a933857341` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

This feature completes the role registry to 20 documented contracts and adds a deterministic coordinator over the
MG-202 composition state:

- **`RoleProfile`** gains `stage`, `inputs` and `limits`; all 15 existing profiles are filled, and five new profiles
  are added: `harmonic_analyst`, `rhythmic_analyst`, `mix_texture_reviewer`, `reviewer`, `coordinator`. Each new
  profile is backed by existing role functions (see research Decision 1).
- **`include/midigenesis/orchestration/coordinator.h`** + **`src/orchestration/coordinator.cpp`** (Qt-free):
  - `SessionConfig` (roles, brief, budgets, parallel workers, seed, provider, model) validated against ranges;
  - `Footprint` / `footprintOf(base, request)` from a private dry run (`specialist_util::dryRun` / `planDryRun`) and
    `mgl::diffProjects`; `overlap(a, b)` returns the shared cells;
  - `mergeProposals(snapshot, proposals)`: deterministic merge (order, invalid, conflict, keep);
  - `Coordinator` class: `run()`, `refresh()`, `cancel()` (atomic), accessors for findings, proposals, run log,
    usage and status; the coordinator stages, never approves.
  - `RunLog`: bounded, redacted, deterministic.
- Optional bounded parallel analysis with `std::async` over the same immutable snapshot, offline, results joined in
  configuration order.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core only (orchestration roles MG-203..MG-217, MGL transactions MG-159, state MG-202).

**Storage**: none (run log in memory, JSON export)

**Testing**: QtTest `test_orch_coordination`:

- **Fixture**: original inline MGL plan (PPQ 96, C major, sections A/B of 4 bars, LEAD, BASS, DRUMS tracks).
- **Independent oracles**: footprints recounted from note lists of an independently applied transaction; score
  revision before and after sessions; provider request count of a counting mock provider.
- Role registry contract test (>= 20, unique, filled), session order, determinism, parallel equality, conflicting
  proposals (same cells, other track, swapped order, locked note, plan revision whole-score), refresh (restaged and
  withdrawn), budgets (steps, provider calls, proposals), cancellation, log bounds and redaction, bad configs.
- A coordinator step in `tests/core_standalone/orchestration_check.cpp`.

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: session of the default 8 roles on a 16-bar fixture in well under a second (Release)

**Constraints**: deterministic offline; no Qt, no transport; coordinator never approves; bounded everything

**Scale/Scope**: 1 header, 1 source, role.cpp/role.h changes, 1 suite, 1 standalone step, docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: offline default, provider optional and budgeted |
| III Modular engines, safe integrations | Pass: changes only as MG-202 staged requests approved by the user |
| IV MIDI correctness | Pass: proposals produced and dry-run by existing roles; lock invariant |
| V Test-first | Pass: red build at `.autonomy/evidence/MG-218/red-phase-build.log` |
| VI Honest quality | Pass: no quality claims; log states measurements and decisions only |
| VII Provenance | Pass: S069 (tool use; parallel use disabled by default) per the register map |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/role.h         # RoleProfile + stage, inputs, limits
src/orchestration/role.cpp                       # 20 profiles
include/midigenesis/orchestration/coordinator.h  # new
src/orchestration/coordinator.cpp                # new
tests/unit/test_orch_coordination.cpp            # new
tests/core_standalone/orchestration_check.cpp    # + coordinator step
docs/orchestration/agent-coordination.md         # new
docs/research/round2-musical-intelligence.md     # + MG-218 note
```

## Complexity Tracking

None.
