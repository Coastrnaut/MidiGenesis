# Tasks: MG-2722 import key trust and duplicated notes; MG-830 residuals proved

**Input**: plan.md, spec.md, data-model.md, contracts/import-warnings.md
**Tests**: requested (test-first); driver `tests/core_standalone/mg2722_import_trust_check.cpp`

## Phase 1: Setup

- [X] T001 Register `backlog.r8_449.ac03..ac06` (driver mg2722_import_trust_check) in tests/core/CMakeLists.txt and add sorted CRLF rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv

## Phase 2: User Story 1 - import key trust and bad notes (P1)

**Independent test**: `ctest -R "^backlog\.r8_449\.ac05$"`

- [X] T002 [US1] Write ac05 in tests/core_standalone/mg2722_import_trust_check.cpp: E major tune with C major signature (positive), C major tune (negative), mg:key text and under 16 notes (negatives), a doubled note and a restrike while sounding (2 duplicates), other-channel doubling and restrike after note-off (none), zero-length and unmatched note-off reported; imported notes equal with and without the warnings
- [X] T003 [US1] Add `import.duplicate_note` ("track = file track, tick = the second note-on, value = pitch") in pass 2 of src/midi/smf.cpp
- [X] T004 [US1] Add `import.key_untrusted` ("track -1, tick 0, value = share in percent") after the parts are made in src/midi/smf.cpp; document both codes in include/midigenesis/midi/smf.h

## Phase 3: User Story 2 - residual proofs (P2)

**Independent test**: `ctest -R "^backlog\.r8_449\.ac0[346]$"`

- [X] T005 [P] [US2] Write ac03 (D dorian song.mid report names the key approximation; D major contrast has none) in tests/core_standalone/mg2722_import_trust_check.cpp
- [X] T006 [P] [US2] Write ac04 (marked bundle: full_composition.mid and score.musicxml read back marked; unmarked bundle reads unmarked) in tests/core_standalone/mg2722_import_trust_check.cpp
- [X] T007 [P] [US2] Write ac06 (plan marks on: energy, tension, motif come back; off: defaults) in tests/core_standalone/mg2722_import_trust_check.cpp

## Phase 4: Polish

- [X] T008 Build mg_core_tests through the token; run `^backlog\.r8_449\.`, the import/export area and `^governance\.(interface_index|r6_test_honesty)$`; run planted mutants (duplicate check off, key check off); record the split proposal in spec.md notes; remove RESUME.md

## Dependencies

T001 first; T002 before T003-T004; T005-T007 independent of US1; T008 last. MVP: US1.

## Phase 5: Convergence

- [x] T009 (the four ids are in main's ledger, .autonomy/ledger.json at bd7d69f60d: MG-5380, MG-5381, MG-5382 and MG-5405, each with MG-2722 as predecessor; the acceptance there holds ac03 to ac06 only. The text about the AI mark: independent reader, true, and T009 closes with the fourth id, C:/GIT/MidiGenesis-tmp/closeout/reads-low-3-fixed-1231.md, part 4, section MG-2722, sha256 70e3f89516, read at 7e9c60c9c7) Allocate a new id for each split item (lock guard by event identity, test backlog.r8_449.ac01; unresolved note matches in the merge report, ac02; AI mark on the production song.mid route; every MIDI export surface compared) and narrow MG-2722's ledger acceptance to the built part per SC-003 (partial)
  The ids (lead ruling 582, 2026-12-31), all pending with MG-2722 as predecessor:
  - Lock guard by event identity (old AC1, test ac01): **MG-5380**.
  - Unresolved note matches in the reimport report (old AC2, test ac02): **MG-5381**.
  - Every MIDI export route compared (old AC-2): **MG-5382**.
  - AI mark on the production export: **MG-5405**. The
    command refuses `--ai-provenance` with `--format production` (src/cli/studio/studio_album_export.cpp:294-295), and File > "Export production
    MIDI..." has no such choice. `--format mid`, `musicxml` and `package` write the mark already (MG-1225).
  Research's two later repairs of the import warnings (key window, duplicates) are MG-5383. The ledger acceptance of MG-2722 holds the built part
  only (ac03 to ac06).

## Gate 4c review (2026-12-25)

- T009 open: no new ids are allocated for the split items and the ledger acceptance is not narrowed (lead's ledger step; SC-003 partial). (Closed 2026-12-31, see T009.)
