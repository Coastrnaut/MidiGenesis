# Implementation Plan: MG-1200 slowest default-tier tests (journal family, kill census, catalog sufficiency)

> Scope amendment 2026-12-21 (spec.md, lead decision): the journal family is out of scope, retired by cf1b87619f. Everything
> here about governance.r6_journal_*, KPT-* and JAT-* is the record of the design built in 43c1f1a30f, not a requirement.

**Branch**: `round8/gate-time-specs` (specs); implementation on a slot branch after MG-1197 lands | **Date**: 2026-12-10 |
**Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1200-mg-1200-slowest-default-tier-tests-journal-census-catalog/spec.md`

## Summary

Three independent parts, in this order (prep note order and review item 7):

1. **Journal family (#1/#3/#4/#10)**: a new setup test `governance.r6_journal_reference` plants a template root once,
   runs the reference on a copy, runs KPT-005's independent planting and reference, and writes labels, root and verdict.
   Kill-point shards (8, fallback 4) and `governance.r6_journal_atomic` require it and copy the template into their own
   folder, keeping modification times, and prove each copy (freeze manifest hash and `git rev-parse HEAD`). A bad
   KPT-005 verdict fails the setup itself. Only `_3` (old shard 3's 15 points) stays serial.
2. **Kill census (#2)**: per-song template import, copied per case; `--songs A-B`, 4 shards.
3. **Catalog sufficiency (#5)**: make `mg::platform::runCommand` thread-safe (cwd and environment passed to the child at
   creation, no process-wide state; new test `core.platform_run_command_threads`), then direct process start instead of a shell (except shell-quoting examples), a 4-worker pool
   with a serial key-ring lane, the `{project}` setup once and copied.

Re-rank from the first post-step-1 gate's cost data before starting (review item 7); a row that is no longer on the tail
is dropped with a note, never forced.

## Technical Context

**Language/Version**: C++20 test programs (mg_core_tests / mg_qt_tests runners), CMake 3.28+ registrations
**Primary Dependencies**: tests/r6/hb (PipelineRoot, three(), contentRoot), tests/r6/pipeline/resume/journal_common.h,
mg::platform::runCommand (include/midigenesis/core/platform.h), CTest FIXTURES_SETUP/REQUIRED, RUN_SERIAL, PROCESSORS
**Storage**: build-tree work folders (`<build>/tests/r6/journal-reference/`, per-shard work dirs)
**Testing**: the changed tests themselves; `--repeat until-fail:20 -j 24` beside a build; planted mutation runs;
`^(governance|docs)\.`; `build.tier`; ctest `--show-only=json-v1` before/after listing
**Target Platform**: Windows x64 of record; Linux/macOS registrations follow (same names, POSIX paths)
**Project Type**: test-suite restructuring
**Performance Goals**: journal family longest ≤ ~150 s (from 345); census shard ≤ ~70 s (from 241); catalog ≤ ~60-90 s
(from 204); estimates until two gates measure them (MG-1009)
**Constraints**: same case ids, seeds, points, songs, examples, assertions; no timeout/sleep/retry change; no fixture
content or hash change; old names kept, new `_N` names only with a map; no helper-exe swap (#2(c)); no Python added;
children killed by own recorded PIDs only
**Scale/Scope**: 6 existing tests changed, 1 setup + 4 journal + 3 census tests added; files: tests/r6/experiments.cmake
(journal block only), tests/r6/pipeline/resume/{journal_common.h, journal_kill_points.cpp, journal_atomic.cpp},
new tests/r6/pipeline/resume/journal_reference.cpp, tests/r6/hb/hb_pipeline_root.{h,cpp} (adopt-a-copy constructor),
tests/cli/studio/script/kill_census.cpp, tests/cli/CMakeLists.txt (census block), tests/cli/studio/catalog/catalog_check.cpp

## Constitution Check

- I Native toolchains: C++ and CMake only. PASS.
- II Qt-free core: no mg_core change; runners unchanged (mg_core_tests stays Qt-free). PASS.
- V Test-first, evidence-backed: planted mutation runs per assertion family (evidence/planted.md), old-to-new maps,
  before/after listings, 20-repetition logs. PASS.
- VI Honest measurement: times from gate manifests only; the table's numbers stay labelled as estimates. PASS.
- Workflow: one commit per step; each split commit carries its map. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1200-mg-1200-slowest-default-tier-tests-journal-census-catalog/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/test-registrations.md
├── checklists/
└── evidence/ (test-name-map.md, od-r8-15-rows.md, planted.md, repeat-20.md, listing-before/after.txt, timing.md)
```

### Source Code (repository root)

```text
tests/r6/experiments.cmake                      journal block: setup test, 8 shards, FIXTURES_REQUIRED, only _3 RUN_SERIAL
tests/r6/pipeline/resume/journal_reference.cpp  new program r6_journal_reference (fixture)
tests/r6/pipeline/resume/journal_common.h       read the fixture (labels, root, KPT-005 verdict, template path)
tests/r6/pipeline/resume/journal_kill_points.cpp  --fixture <dir>: copy template, no planting/reference/KPT-005 run
tests/r6/pipeline/resume/journal_atomic.cpp     --fixture <dir>: same
tests/r6/hb/hb_pipeline_root.{h,cpp}            PipelineRoot adopting a copied planted tree (owns and removes the copy)
tests/cli/studio/script/kill_census.cpp         --songs A-B; per-song template + copy; copy-equals-import check
tests/cli/CMakeLists.txt                        census block: 4 registrations, own work dirs
tests/cli/studio/catalog/catalog_check.cpp      runCommand path, shell-quoting list, 4-worker pool, key-ring lane, project template
include/midigenesis/core/platform.h, src/platform/platform.cpp   runCommand: cwd + environment overrides at child creation
                                                (CreateProcessW lpCurrentDirectory/lpEnvironment; POSIX spawn with chdir);
                                                no current_path, SetEnvironmentVariable/putenv or SetErrorMode per call
tests/core_standalone/ (beside r7_platform_seam_check) new core.platform_run_command_threads (4 threads, own cwd/env)
```

**Registration**: governance.r6_journal_reference is a new program with no old Python harness, so it is registered with
`mg_test_program` plus `add_test`, not `mg_r7_converted_test`.

**Structure Decision**: tests/r6/experiments.cmake and tests/r6/hb are also in MG-1198's area; this feature edits only
the journal block and adds one constructor (disjoint lines). Whichever of MG-1198 and MG-1200 lands first merges first;
the other merges main before its final tests (build engineer review).

## Design notes

- **Shard mapping**: points list unchanged. `--shard K/4` is unchanged (i mod 4 = K-1). `--shard K/8` uses the MG-1200
  layout: K = 3 takes old shard 3's points (i mod 4 = 2, the timing-sensitive set); the other 45 points, in list order,
  are dealt round-robin to K = 1, 2, 4, 5, 6, 7, 8. A split of `_3` (if over ~170 s) uses `--shard 3a/8` and `3b/8` (`_3`,
  `_9`), each at most ~85 s. Map in evidence/test-name-map.md, generated from `--list-points`, not by hand.
- **Fixture failure**: setup test failure → CTest marks dependents "Not Run" and the invocation exits non-zero; verified
  with a planted reference failure (T-task) before relying on it.
- **Copy validity** (review): the copy keeps modification times (per-file last-write time set from the source, as CMake
  `file(COPY)` does; never `copy_directory` semantics); a template with an absolute .git path (`.git` file of a worktree,
  `objects/info/alternates`) is refused; after copying, the freeze manifest hash and `git rev-parse HEAD` of copy and
  template must be equal, else KPT-000/JAT-000. The fixture's own reference also runs on a copy. Fallback: replant per
  shard.
- **Census**: template per song imported once under `<work>/template-NN`; each case copies it to `<work>/song-NN`
  (removed first); the copy-equals-import check compares `inspect()` of the copy with that of one fresh import.
- **Catalog**: example numbers and `exN`/`reqN` paths assigned in a first pass, dispatch in a second; output collected
  per example and printed in example order, so lines are identical; examples touching `keys` commands or the key-ring
  ledger run on lane 0 in order.

## Complexity Tracking

| Item | Why needed | Simpler alternative rejected because |
|---|---|---|
| Adopt-a-copy PipelineRoot | shards must own and remove their copy like a planted root | re-planting per shard is the cost being removed |
| Worker pool in catalog_check | 204 s of sequential process starts | shell removal alone saves ~1/3 at most |
