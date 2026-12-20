# Tasks: A re-imported MIDI file becomes a candidate against the version it came from (MG-1452)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reimport-candidate.md, quickstart.md
**Tests**: requested by the acceptance (`core.candidate.reimport_against_origin`).

## Phase 1: Setup

- [ ] T001 Declare `ReimportCounts`, `ReimportCandidate`, `countReimportDiff`, `originFromManifest` and `reimportAsCandidate` (contract steps 1-6) in include/midigenesis/orchestration/reimport_candidate.h (Qt-free, namespace mg::orch)

## Phase 2: Foundational

- [ ] T002 Implement the pure `countReimportDiff` in src/orchestration/candidates/reimport_candidate.cpp: tracks by position; notes paired one to one in (start, pitch) order, same pair with other length or velocity = changed, leftovers added/removed; control events compared by (tick, type, a, b) as multisets; tempo map events by tick (new value, new tick or vanished tick = one change each)

## Phase 3: User Story 1 - edited file becomes a candidate (P1)

**Independent test**: export A, commit B on main, re-import edited file, heads unchanged, draft parent A, counts 2/1/1/1/0/1.

- [ ] T003 [US1] Write tests/core_standalone/reimport_candidate_check.cpp: planted song, version A exported with the MG-510 export, B committed on main, the file edited (2 added, 1 removed, 1 changed, 1 controller, 1 tempo), re-import against A by name and then by manifest; check every branch head unchanged, the new branch `reimport/<stem>` (then `-2`) with head parent A, author import, scope with file name and SHA-256 and no folder, and the counts
- [ ] T004 [US1] Register `core.candidate.reimport_against_origin` (PASS_REGULAR_EXPRESSION "reimport_candidate_check: OK", TIMEOUT 300) in tests/candidate_comparison.cmake
- [ ] T005 [US1] Implement `originFromManifest` (member `revision` of `<stem>.manifest.json`, ignored when `workspace` differs or it is unreadable) and `reimportAsCandidate` (read, origin, lock refusal, unchanged refusal, free branch name, createBranch draft at origin, commit as fileImport person) in src/orchestration/candidates/reimport_candidate.cpp

## Phase 4: User Story 2 - refusals (P2)

- [ ] T006 [US2] Extend tests/core_standalone/reimport_candidate_check.cpp with the refusals: unchanged file, no origin and no manifest, unknown origin, manifest of another workspace, locked origin, unreadable file; each leaves the branch list and main's history unchanged and carries its code (`cand.reimport.unchanged`, `cand.reimport.origin`, `cand.reimport.locked`, `ws.import.read`)

## Phase 5: Polish

- [ ] T007 Build `reimport_candidate_check` and run `core.candidate.reimport_against_origin` plus `core.candidate_browser` and the MG-1392 re-import test through the test token (quickstart.md)

## Dependencies

T001 -> T002 -> T005; T003/T004 before T005 (test first); T006 after T005; T007 last. US2 depends on US1's function.

## Parallel examples

T003 and T004 touch different files and can be written together.

## Implementation strategy

MVP is US1 (T001-T005); US2 adds the refusal cases to the same program.
