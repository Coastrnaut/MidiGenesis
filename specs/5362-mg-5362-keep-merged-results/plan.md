# Implementation Plan: Finished parts are kept when their combined draft can't be saved

**Branch**: `feat/mg-5362-keep-merged-results` | **Date**: 2026-12-30 | **Spec**: [spec.md](spec.md)

**Input**: `specs/5362-mg-5362-keep-merged-results/spec.md`; changes the shared writer of MG-373 and the outcome lists of MG-4432.

## Summary

`runParallelBatch` gets one helper that stores every finished part that has no candidate yet. It runs on each way out on which the joined draft isn't stored: the
draft moved, the head can't be read, the save fails, or a held-back part can't be stored. `runFullSongWorkflow` reads `baseMoved`, which it ignores today: such parts
become missing with their own reason, and the compose asks nothing more.

## Technical Context

**Language/Version**: C++20, `mg_core` only (no Qt, no network).
**Primary Dependencies**: none new.
**Storage**: the song folder through `storeIngestedCandidate`; no new record type and no schema change.
**Testing**: CTest, two new names in one new core program, with the in-memory store and its commit faults; local work functions, no AI.
**Target Platform**: Windows x64 of record; Linux and macOS through the same code.
**Project Type**: desktop application and command-line tools over a Qt-free core.
**Performance Goals**: none on the normal way (no extra write or read). On the fault way one stored candidate per finished part.
**Constraints**: `BatchReport::digest()` and every report without a fault stay byte for byte; no golden song changes.
**Scale/Scope**: 3 source files and 2 headers, about 80 lines; one test file, about 250 lines.

## Constitution Check

| Principle | Check |
|---|---|
| I. Native toolchains | C++ and CTest only. Pass. |
| II. Local-first, Qt-free core | `mg_core`, no Qt, no network. Pass. |
| III. Safe optional integrations | nothing is sent or resent; after a moved draft less is asked. Pass. |
| IV. MIDI correctness | notes and exports not touched. Pass. |
| V. Proportionate verification | red first, one test per way out, existing batch and compose tests unchanged. Pass. |
| VI. Honest claims | a compose no longer calls a part written that isn't in the draft. Pass. |
| VII. Privacy | no new text or record leaves the song folder. Pass. |

W1 and W2 are new words for a person and wait on the owner's word list. Checked again after the design below: unchanged.

## Project Structure

### Documentation (this feature)

```text
specs/5362-mg-5362-keep-merged-results/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/kept-parts.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
src/orchestration/parallel_roles.cpp, include/midigenesis/orchestration/parallel_roles.h          # keep on every way out without a draft
src/orchestration/full_song_workflow.cpp, include/midigenesis/orchestration/full_song_workflow.h  # moved draft: missing parts, stop, no review
src/orchestration/song_outcome.cpp                                                                # the reason's words
tests/workspace/parallel_context/results_kept_check.cpp, tests/workspace/CMakeLists.txt           # core.parallel_results_kept, core.full_song_moved_draft
```

**Structure Decision**: no new source file. `concurrent_realisation.cpp` and `role_schedule.cpp` call the same writer and need no change.

## Design

1. **Which parts.** Finished = the job is a generation, its work gave no error, and its answer was accepted with a change. The helper looks at the answers of the
   workers, not at the report, so it also finds the parts behind the one at which the writer failed.
2. **The helper.** For each finished part without a candidate, in plan order: `storeIngestedCandidate` with the same arguments as today. A failure is noted (the first
   one is remembered) and the next part is tried. It returns how many finished parts have a candidate now and how many there are. A held-back part whose write failed is
   tried once more here; the store finds a candidate that is there already, so nothing is stored twice.
3. **Ways out that keep first.** (a) a held-back part can't be stored; (b) the head can't be read; (c) the head has moved; (d) the joined song can't be made into a version or saved.
   (a), (b), (d) end with the first error; its message gets W1. (c) goes on with the report; `candidateRecordHash` is filled in for each part. If one can't be stored in
   (c), the batch ends with that error and W1. With no finished part W1 is left out.
4. **Outcome.** A part stays `merged` in the batch report when the draft moved, as `tests/core_standalone/parallel_roles_check.cpp` asks today, and `digest()` isn't touched.
5. **Whole-song compose.** When `baseMoved` is set, each `merged` job of that batch is counted as a conflict in its stage, its window record and its end get the
   outcome `Conflict` with the code `orch.parallel.base_moved`, and `missingReasonFor` maps that code to the new reason `draft_moved` before it looks at the outcome.
   The stage loops end as they do after `SongStop`, without a stop record, because no service declined anything. Windows without an end are "not asked", as today.
6. **The draft that is named.** After a moved draft the compose reads the draft branch again and names that version. When it can't be read, the compose ends with that error;
   the candidates are stored by then.
7. **Review.** Not run after a moved draft, reported as after a stop.

## Plants (patches only, in `C:/GIT/MidiGenesis-tmp/spec-handover/mg-5362/`, run only after the owner's own yes)

- P1: way out (d) returns the error at once → `core.parallel_results_kept`, the failed draft red.
- P2: way out (c) sets `baseMoved` only → the moved draft red.
- P3: the helper ends at its first failure → "2 of 3" red.
- P4: way out (a) returns at once → the held-back case red.
- P5: the compose ignores `baseMoved` → `core.full_song_moved_draft` red.

## Complexity Tracking

No violation.
