# Implementation Plan: MG-457 Candidate generation UI

**Branch**: `worktree-agent-a7f7444ad5f4fe8bf` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/457-mg-457-candidate-generation-ui/spec.md`

## Summary

Core (`include/midigenesis/orchestration/variant_jobs.h`, `src/orchestration/variant_jobs.cpp`, mg_core, no Qt, no
network): a `VariantJobService` over the MG-359 session service and the workspace service. `request` validates a
`VariantJobSpec` (task, count 1..8, base seed, tracks, engine, provider profile, limits) and stores one `variant.job`
event on the task before anything runs. Work is split so a host can compute off its UI thread: `next` writes a
`variant.start` event for the next variant without a result (or a `variant.result` "not run" row when a cumulative
limit or a cancel stops the job) and returns the work item (index, seed, the task's base snapshot, ingestion scope,
tracks); the caller runs a `VariantGenerator` (pure computation over a copy); `finish` checks the role result through
MG-362 `ingestRoleResultJson` against the task scope and stores accepted variants as MG-363 candidates
(`storeIngestedCandidate`, `requireTaskRow`), then one `variant.result` event. `run` loops next/generate/finish on the
calling thread (core, CLI, tests). `load` and `list` rebuild jobs from events only (oldest first) and never run
anything. `nativeVariantGenerator()` is the offline engine: MG-113 `regenerateRegion` on a copy of the base score for
the chosen tracks and the task's bars with the variant seed, then `patchBetween` and `roleResultDocument`.

GUI (`src/gui/variant_generation_panel.{h,cpp}`, mg_gui): `VariantGenerationPanel` (QWidget) with count, seed, track
list, engine label, three limit spin boxes (0 shown as "no limit" for tokens and time), a live limits label, Generate,
Continue, Cancel, the "earlier request may have been charged" acknowledgement for provider-backed jobs, a job selector,
a results table and a status line. Generation runs per variant: `next` and `finish` on the UI thread (store access stays
on the thread that owns it), the generator on a worker thread through QtConcurrent with a QFutureWatcher, so no
generation work runs on the UI thread. Read-only projects show jobs with generation disabled and the reason.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets and Concurrent for the panel only
**Primary Dependencies**: MG-359 SessionService, MG-360 assignment (role, scope, base revision), MG-362 ingestion,
MG-363 candidate store, MG-113 regenerateRegion, workspace events (no schema migration)
**Storage**: append-only events on the task subject (`variant.job`, `variant.start`, `variant.result`); candidates in
the MG-363 storage; memory store and the SQLite adapter (`mg_workspace_qt`) in tests
**Testing**: `core.variant_jobs` (Qt-free, memory store; runs in the core-only preset), `test_variant_generation_panel`
(QtTest offscreen over a real SQLite project file: persistence across reopen, limits text, accessibility, read-only)
**Target Platform**: Windows x64 native
**Performance Goals**: a 3-variant offline job over a 20-bar fixture completes in well under a second (not a claim
about larger scores)
**Constraints**: GUI never touches the database (`governance.workspace_access`); no provider call in tests; no work on
the UI thread besides store writes and ingestion checks
**Scale/Scope**: count <= 8, tracks <= 8, job event payload <= 16 KiB

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC, CMake presets, Qt 6 Widgets |
| II Qt-free deterministic core | Pass: service and native engine in mg_core; seeds base + i; native results deterministic |
| III Safe optional integrations | Pass: provider generators are host-supplied through the existing factory path; mocks in tests |
| IV MIDI correctness / locks | Pass: every variant goes through MG-362 scope and lock checks; locked tracks refused up front |
| V Test-first | Pass: red build of both tests recorded before implementation |
| VI Honest claims | Pass: unknown usage shown as unknown; mock provenance flagged; no quality claims |
| VII Privacy | Pass: records hold ids, seeds, hashes, codes and counts only (no prompts, no provider text) |
| Studio 2.0 durability | Pass: job saved before work; candidates committed before listed; no work on reopen |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/457-mg-457-candidate-generation-ui/
├── plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/variant-jobs.md
└── checklists/requirements.md, checklists/generation-ux.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/variant_jobs.h, src/orchestration/variant_jobs.cpp
src/gui/variant_generation_panel.h, src/gui/variant_generation_panel.cpp
tests/core_standalone/variant_jobs_check.cpp, tests/composer_controls.cmake (included from tests/CMakeLists.txt)
tests/gui/test_variant_generation_panel.cpp
docs/round3/research/mg-457-candidate-generation-ui.md, docs/research/sources.json, docs/research/source-register.md
```

**Structure Decision**: new files only, disjoint from the MG-447..456 agents (brief, plan card, approval inbox,
proposal detail); the only shared edits are the include line in tests/CMakeLists.txt and the source registers.

## Complexity Tracking

No constitution violations.
