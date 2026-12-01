# Tasks: MG-412 Ghost notes

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/ghost-contract.md, quickstart.md
**Tests**: requested (test-first; red-phase log before implementation).

## Phase 1: Setup

- [ ] T001 [P] Register S500 (FL Studio manual, Piano roll ghost notes) and add MG-412 to S426 informs in docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/ghost-notes.md; run `python -I scripts/research_check.py`
- [ ] T002 [P] Register CTest `core.pianoroll_ghosts` (PASS `pianoroll_ghosts_check: OK`) in tests/pianoroll.cmake

## Phase 2: Foundational

- [ ] T003 Declare `HitPolicy::Inspect`, `HitCandidate::context`, `DrawLayer::GhostEdge` (after Ghost), `kGhostAlphaFloor = 48`, `RenderTheme::dimGhosts` (default true) and `effectiveGhostAlpha` ("dim ? max(ghostAlpha, 48) : 255") per contracts/ghost-contract.md in include/midigenesis/pianoroll/hittest.h and drawlist.h, with minimal stubs
- [ ] T004 Write tests/core_standalone/pianoroll_ghosts_check.cpp and record the failing run in .autonomy/evidence/MG-412/red-phase.log

## Phase 3: User Story 1 - ghosts never editable (P1)

- [ ] T005 [US1] Tests: random songs x layer settings x every 2nd pixel: ActiveTrackOnly returns no context candidate; Inspect returns all visible candidates with context == (track != active) and no editable context candidate; locked/non-editable active layer gives non-editable candidates; AllEditable marks non-active candidates context
- [ ] T006 [US1] Implement Inspect and the context flag in src/pianoroll/hittest.cpp

## Phase 4: User Story 3 - distinguishable overlaps (P1)

- [ ] T007 [US3] Tests: every GhostEdge batch follows all Ghost batches and precedes Active; one edge rect per ghost fill rect with the same rectangle and note; ghost fills have outline None; edge styles carry the note style's outline (Thin, Dashed when locked); dimmed overlap composite differs from both single colours
- [ ] T008 [US3] Implement the ghost outline pass in src/pianoroll/drawlist.cpp (edges collected in the ghost loop, emitted after it with a barrier per track)
- [ ] T009 [US3] Add `ghostOverlapOutlines` to tests/gui/test_layered_roll_raster.cpp (lower ghost outline pixels visible inside the upper ghost's area in an offscreen render)

## Phase 5: User Story 2 - optional dimming (P2)

- [ ] T010 [US2] Tests: dimGhosts on -> ghost fill alpha = max(ghostAlpha, 48); off -> 255; active fills unchanged; cues identical (outline style and labels) in both settings
- [ ] T011 [US2] Implement dimming and floor in src/pianoroll/drawlist.cpp

## Phase 6: Polish

- [ ] T012 Confirm the MG-411 fixture and all MG-407..MG-411 checks pass unchanged; update specs/407-mg-407-render-architecture/contracts/pianoroll-render-contract.md layer list
- [ ] T013 Release build -j 16, targeted ctest, core-only build and ctest; save .autonomy/evidence/MG-412/verification.log

## Dependencies

Setup -> Foundational -> US1 -> US3 -> US2 -> Polish (US2 and US3 touch the same function; sequential).

## Implementation Strategy

MVP = US1 (the acceptance guarantee); US3 and US2 complete the display requirements in the same commit set.
