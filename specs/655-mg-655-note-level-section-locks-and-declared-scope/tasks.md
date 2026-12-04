---

description: "Task list for MG-655 (R6-029) note-level section locks and declared scope"

---

# Tasks: Note-level section locks and declared scope

**Input**: Design documents from `specs/655-mg-655-note-level-section-locks-and-declared-scope/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/scope-check.md, quickstart.md

**Tests**: required (test-first). Named tests: `core.r6_section_lock_notes` (US1, US2), `core.r6_declared_scope` (US3).
Existing suites (`core.workspace`, `core.region_locks`, merge checks) are named by prefix only and must stay green.

## Phase 1: Setup

- [ ] T001 Register `core.r6_section_lock_notes` and `core.r6_declared_scope` (mg_core_tests programs `r6_section_lock_notes_check`, `r6_declared_scope_check`, PASS_REGULAR_EXPRESSION `<name>_check: OK`, MG-647 foreach pattern) in tests/CMakeLists.txt and re-run `cmake --preset windows-msvc`

## Phase 2: Foundational (shared check, blocks all stories)

- [ ] T002 Add `lockedSectionRegions(const Composition&)` and `noteSoundsIn(const Note&, const RegionLock&)` declarations in include/midigenesis/core/region_locks.h and implement them in src/core/region_locks.cpp (valid bar ranges only: startBar >= 0, bars > 0, no overflow; sounding interval `[start, start + max(duration, 1))`)
- [ ] T003 Create include/midigenesis/workspace/scope_check.h with `DeclaredScope` ("tracks <= 256, unique, each present in the version before or after; empty = every track"; "begin, end: both or neither; 0 <= begin < end"), `kMaxDeclaredScopeTracks`, `validateDeclaredScope`, `changedNoteIds`, `outOfScopeNoteIds`, `lockedSectionNoteChanges`, `noteInLockedSection`, `describeNoteIds` per contracts/scope-check.md
- [ ] T004 Implement src/workspace/scope_check.cpp (sorted unique ids, at most 20 ids in text plus ` (+N more)`; `ws.service.scope` for malformed scopes)

## Phase 3: User Story 1 - A locked section protects its notes on every commit (P1) MVP

**Independent test**: `core.r6_section_lock_notes` (commit part).

- [ ] T005 [US1] Write the commit-path cases of tests/core_standalone/r6_section_lock_notes_check.cpp first: whole-score pitch change, addition and deletion inside locked "chorus" (bars 3-4) refused `ws.service.locked` naming `section:chorus` and the note id, head unchanged; agent proposal on a draft branch refused; notes outside (including one ending exactly at the section start) commit; a note starting before the section and sounding into it is protected; unlock by the person then edit succeeds; a refusal leaves the head envelope hash and the stored song bytes unchanged (FR-010); observe the note-id assertion fail before T006
- [ ] T006 [US1] In src/workspace/service.cpp `prepare`, append the note ids of `lockedSectionNoteChanges` to a `ws.service.locked` refusal that names a `section:` item

## Phase 4: User Story 2 - A selective merge drops and reports clashing notes (P1)

**Independent test**: `core.r6_section_lock_notes` (merge part).

- [ ] T007 [US2] Add the merge cases to tests/core_standalone/r6_section_lock_notes_check.cpp first: incoming edit of a chorus note and a verse note (verse applied, chorus `locked` conflict, in `droppedNotes`, staged result keeps the target chorus note); incoming addition inside the chorus dropped and reported; merge outside the section stages clean and commits with empty `droppedNotes`; staged results never differ inside the locked section; observe failure before T008-T009
- [ ] T008 [US2] Add `std::vector<StableId> droppedNotes` to `StagedMerge` in include/midigenesis/workspace/selective_merge.h (sorted, unique; ids of note conflicts with reason `locked`)
- [ ] T009 [US2] In src/workspace/selective_merge.cpp treat notes whose current or incoming version sounds inside a locked section of the target as locked (via `noteInLockedSection`), fill `droppedNotes`

## Phase 5: User Story 3 - Declared scope (P2)

**Independent test**: `core.r6_declared_scope`.

- [ ] T010 [US3] Write tests/core_standalone/r6_declared_scope_check.cpp first: Bass [7680, 15360) in-scope change commits; Lead note or Bass note at tick 0 refused `ws.service.out_of_scope` listing ids with nothing stored; addition and deletion outside refused; malformed scopes (one bound, negative start, end <= start, > 256 tracks, duplicate track, unknown track) refused `ws.service.scope`; no declared scope commits anywhere; move across the boundary is in scope; more than 20 out-of-scope ids gives ` (+N more)`; selective merge with a track and region scope passes the shared check and `ws.merge.out_of_scope` is raised for a result that reaches outside (pure `mergeEnvelopes`-level guard through `outOfScopeNoteIds`); observe failure before T011-T012
- [ ] T011 [US3] Add `std::optional<DeclaredScope> declaredScope` to `ChangeRequest` in include/midigenesis/workspace/service.h and check it in src/workspace/service.cpp `prepare` after the lock check (`ws.service.scope`, then `ws.service.out_of_scope`)
- [ ] T012 [US3] In src/workspace/selective_merge.cpp check the staged result against the merge scope with `outOfScopeNoteIds` (ignoring notes of tracks removed by the merge) and refuse `ws.merge.out_of_scope`

## Phase 6: Polish and evidence

- [ ] T013 Build windows-msvc-release (below-normal, -j 8); core-release build and tests skipped in the slot (B6, the gate covers them)
- [ ] T014 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_section_lock_notes|core\.r6_declared_scope)"` reports Total Tests: 2; run both named tests
- [ ] T015 Merge main, rebuild, run the full Release ctest (-j 8, below-normal); rerun load-related timeouts alone
- [ ] T016 Write evidence under .autonomy/evidence/MG-655/ (command, exit code, log sha256, revision) for the named tests and the full Release suite
- [ ] T017 Confirm `grep -c "\- \[ \]" specs/655-mg-655-note-level-section-locks-and-declared-scope/checklists/*.md` prints 0 for every file and send the P9 report

## Dependencies

- T001 -> T002 -> T003 -> T004 -> (US1, US2, US3). US1 and US2 share the test file (sequential). US3 depends only on Phase 2.
- T008 before T009; T011 and T012 after T010. Polish after all stories.

## Parallel opportunities

- T010 [US3] test can be written alongside T005/T007 (different file) once Phase 2 headers exist; implementation tasks touch
  shared files (service.cpp, selective_merge.cpp) and run sequentially.

## Implementation strategy

MVP = Phase 1-3 (commit-path note-level section locks); then merge (US2); then declared scope (US3); then evidence.
