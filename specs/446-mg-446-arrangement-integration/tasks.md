# Tasks: MG-446 Arrangement integration (phase gate)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/gate.md, quickstart.md
**Tests**: the feature is a gate; the gate is written first and its first run is recorded.

## Phase 1: Setup

- [X] T001 Write docs/round3/research/mg-446-arrangement-integration.md (S624 new; S085 also informs) and register S624 in docs/research/sources.json, docs/research/source-register.md and docs/round3/research/research-review.md; run `python -I scripts/research_check.py`
- [X] T002 Register CTest `core.arrangement_integration` (`arrangement_integration_check: OK`, TIMEOUT 600) in tests/arrangement.cmake

## Phase 2: User Story 1 - plan, rearrange, restart, export (P1)

- [X] T003 [US1] Write tests/core_standalone/arrangement_integration_check.cpp per plan.md step 1 with the large fixture ("160 bars of 4/4 at 120 BPM ... 20 tracks x 5,000 notes"), expected end tick 307,200 and 320.000 s, constraints `form`/`length`, provenance (main versions by `user`; alternative kind alternative, author `user`, reason "Arrangement template ...", fork point; agent draft `agent:melody`); timings printed
- [X] T004 [P] [US1] Write tests/gui/test_arrangement_integration.cpp: on-disk workspace (StudioDocument::attachWorkspace) with a 48-bar fixture; constraints and energy target; section move via StudioDocument::apply; region lock via RegionLockPanel; template alternative via ArrangementTemplatePanel; destroy the document; attach a new one to the same directory; tokens, constraints, region locks and branches unchanged; exporter::exportProductionMidi into a new folder; read the song file back: conductor first track without notes, end tick and seconds exact; existing destination refused
- [X] T005 [US1] Build and run both gates; record the first run in .autonomy/evidence/MG-446/first-run.log; fix product defects found (if any) in their owning module with a regression check

## Phase 3: User Story 2 - locks and read models after restart (P1)

- [X] T006 [US2] In tests/core_standalone/arrangement_integration_check.cpp after restart: agent overlay lists the candidate, timeline comparison of main vs alternative, branch heads unchanged; re-lock the intro and assert an agent candidate inside it is refused (ws.service.locked)

## Phase 4: Polish

- [X] T007 Release build -j 16; ctest -R "core.arrangement_integration|test_arrangement_integration|core\.|timeline|arrangement|region|overlay|compare|workspace|^ux\.|^docs\.|^research|^governance" -j 16; core-only build + core ctest; logs and README in .autonomy/evidence/MG-446/

## Dependencies

Setup -> US1 -> US2 -> Polish; T004 parallel with T003.

## Implementation Strategy

MVP = US1 (the acceptance gate). Optional real validation (owner walkthrough of the studio) is separate and not claimed.

## Phase 5: Convergence

- [X] T008 Exercise the MG-433 markers (8 section markers in song order with exact begin/end ticks), MG-435 range selection of the intro (exact ticks, notes counted, region-lock-independent) and MG-436 fit-song (bar 160 end inside the canvas) on the reopened song in tests/core_standalone/arrangement_integration_check.cpp per FR-001 (partial)
