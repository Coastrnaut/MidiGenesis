# Tasks: MG-510 Candidate export

**Input**: spec.md, plan.md, data-model.md, contracts/candidate-export.md, research.md, quickstart.md
**Tests**: required (test-first). Optional real validation (owner opens an export in a DAW) is separate and not claimed.

## Phase 1: Setup

- [X] T001 Register sources S904, S905 and docs/round3/research/mg-510-candidate-export.md; run `python -I scripts/research_check.py`
- [X] T002 Register `core.candidate_export_standalone` in tests/candidate_decisions.cmake (artifact folder under the build tree)

## Phase 2: Foundational (test first)

- [X] T003 Write the failing check tests/core_standalone/candidate_export_check.cpp (fixture per plan; workspace counters; manifest oracle; MIDI re-parse; WAV parse; bundle directory and CRCs; collision, failure injection, tamper)
- [X] T004 Declare include/midigenesis/orchestration/candidate_export.h; record the red build in .autonomy/evidence/MG-510/red-phase.log

## Phase 3: User Story 1 - Export without changing the song (P1)

- [X] T005 [US1] Implement request validation ("at least one format; expectedHash required; directory must exist; baseName sanitized and non-empty"), version resolution and content check, MIDI/WAV/bundle bytes in src/orchestration/candidate_export.cpp
- [X] T006 [US1] Assert files, MIDI equality, WAV validity and workspace counters unchanged in tests/core_standalone/candidate_export_check.cpp

## Phase 4: User Story 2 - Manifest ties files to the version (P1)

- [X] T007 [US2] Implement the manifest (mg.candidate-export/1 fields, files, bundle_entries) and `verifyExport` in src/orchestration/candidate_export.cpp
- [X] T008 [US2] Assert manifest identities (revision, sequence, content and score hash, candidate record, origin), digests recomputed independently, tamper detected, bundle inner manifest, in tests/core_standalone/candidate_export_check.cpp

## Phase 5: User Story 3 - Never overwrite (P1)

- [X] T009 [US3] Implement pre-checks, hard-link publication with checked-rename fallback, cleanup of only this export's files, `exportFileNames`, `suggestFreeExportName` in src/orchestration/candidate_export.cpp
- [X] T010 [US3] Assert collision refusal (existing bytes equal, nothing new), failure injection cleanup, free-name suggestion, in tests/core_standalone/candidate_export_check.cpp

## Phase 6: Studio entry (FR-007)

- [X] T011 Extend tests/gui/test_candidate_decisions_panel.cpp: choose formats and folder, Alt+X exports, written names shown, workspace unchanged
- [X] T012 Extend src/gui/candidate_decisions_panel.{h,cpp} (MIDI/WAV/bundle boxes, folder and base name fields, Export Alt+X); update docs/round3/ux/{capability-map.md,keyboard.md} and regenerate the inventory

## Phase 7: Polish

- [X] T013 Release build, targeted tests plus MG-507..509 regressions, Qt-free core Release build and core tests; logs under .autonomy/evidence/MG-510/

## Dependencies

T001-T002 -> T003-T004 -> US1 -> US2 -> US3 -> T011-T012 -> T013.

## Implementation strategy

MVP is US1-US3 in the core (they share one function); the panel exposes it.
