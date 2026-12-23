# Implementation Plan: Automatic revision starts from the song, not from a new one

**Branch**: `fix/mg-4158-4159-lost-edits` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4158-mg-4158-auto-revise-starts-from-the-song/spec.md`

## Summary

`orch::runArm` (MG-682) compiles the plan at seed 1 and revises that song (src/orchestration/revision_arms.cpp:125-127).
It is changed to take the starting song as an input (`mgl::Project`: the plan and the score). `studio auto revise`
(MG-2720, src/cli/studio/studio_auto.cpp:723-810) reads main's head, checks that main holds a plan equal to `--plan`,
passes main's score as the start, creates the draft from that revision and keeps the start's plan state, constraints
and everything outside the located part. Resample takes the whole located track from each round's newly made song.
Rounds whose candidate changes locked music are refused (`locked`). The MG-682 test passes the seed 1 song as its start,
so its checks are unchanged; there is no product option for the old start (AC-5).

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core (orchestration, mgl, workspace), the studio CLI host (`midigenesis_ws`)

**Storage**: the song workspace store (one draft branch and one version per run, as today)

**Testing**: CTest; core check `core.r6_revision_arms` (MG-682), CLI tests `backlog.r8_447.ac01/ac02` (MG-2720) and new
`backlog.mg4158.ac01..ac04` (CMake script driving the real `midigenesis_ws`)

**Target Platform**: Windows x64 (record); Linux and macOS build the same code

**Project Type**: desktop app plus CLI; this change is in the core and the CLI command

**Performance Goals**: unchanged (the start check reads one snapshot; resample compiles once per round, as today)

**Constraints**: mg_core stays Qt-free; offline; no provider; nothing written before every check passed

**Scale/Scope**: 3 source files, 1 core test edit, 1 new CLI test file, generated CLI references

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | MSVC/CMake only; no new tool |
| II Local-first, deterministic core | runArm stays deterministic for a given start, seed base and rounds; Qt-free |
| III Modular engines | no engine change; the loop reuses the MGL transaction and compiler |
| IV Verified MIDI correctness | the draft is validated by the workspace commit as today; locks checked per round |
| V Proportionate verification | one CLI test per AC, each with its planted fault; the existing MG-682/MG-2720 tests kept |
| VI Honest quality | the record and the output name the start; no quality claim |
| VII Provenance | the version's reason still names the record sha256; `start_revision` added |
| Studio 2.0 (durable composition, human control) | the person's edits and locks are kept; nothing promotes; refusals write nothing |

Gate: pass. Post-design re-check: pass (no new dependency, no new public option).

## Project Structure

### Documentation (this feature)

```text
specs/4158-mg-4158-auto-revise-starts-from-the-song/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/auto-revise.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/revision_arms.h   # runArm(arm, caseId, const mgl::Project& start, constraint, options)
src/orchestration/revision_arms.cpp                 # start checks, start = the given song, resample takes the part, locked refusal
src/cli/studio/studio_auto.cpp                      # main's head as start, plan match, draft from that revision, start_revision
tests/orchestration/revision/revision_arms_check.cpp  # MG-682: passes the seed 1 song as start
tests/r6/autonomy/cli/auto_revise_start.cmake       # new: backlog.mg4158.ac01..ac04
tests/r6/autonomy/cli/revise/                        # new constraint and edit files for the test
tests/cli/CMakeLists.txt                             # registration
tests/resources/generated/reference/cli/*            # regenerated (output field, refusal codes)
docs/cli/README.md                                   # one paragraph
```

**Structure Decision**: keep the loop in mg_core and the store work in the CLI command, as today.

## Design

1. **Start checks (core, before any round)**: the located track exists in the plan and in the start score; the plan's
   timeline (resolution, tempos, metres) equals the start score's time map. Else `revision.start_mismatch` with the
   reason (the CLI maps it to `studio.validation.revision_start_mismatch`, exit 5).
2. **Start**: `best = start`; `initialDistance = constraintDistance(start.score)`; the brief re-check compares with
   `start.score`. Located repair is unchanged (it applied `regenerate_phrase` to `best`, which now is the start).
3. **Resample**: compile the plan at the round seed with the start's pad and bass guard (MG-1544); candidate = start
   with the located track's unlocked notes replaced by the new song's notes of that track (new note numbers from the
   candidate's own counter), the engine record set to the plan's engines. Then every other part equals the start; a
   check `part_leak` (hash of every other track before and after) refuses a round where it does not.
4. **Locks**: a candidate with `orch::lockViolations(start.score, candidate.score)` not empty is refused with `locked`.
5. **CLI**: snapshot main; no plan → `studio.validation.revision_no_plan`; `dumpCanonical(main plan) !=
   dumpCanonical(--plan)` → `studio.validation.revision_plan_mismatch` (exit 5, nothing written). The start project is
   `{main plan, main score}`. The draft is created from `snapshot.revision.id` (not from the name `main`). The proposed
   envelope keeps the start's plan state (attached, or detached with its reason) and its constraints. The output adds
   `start_revision`.
6. **MG-682 test**: builds `Project{plan, compile(plan, seed 1)}` and passes it; every assertion stays.

## Complexity Tracking

None.
