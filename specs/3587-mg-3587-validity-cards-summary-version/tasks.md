# Tasks: New validity cards and summary version, held by a read-only check

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md. One script file, so tasks run in order (no [P]).

## Phase 1: Setup

- [X] T001 Create tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake with inputs ROOT, GIT, STUDIO, WORK, MODE (check|planted), DATA (default ROOT), an LF-sha256 helper and a fail helper printing "mg3587_validity_cards: FAIL <hold>: ..." (holds: cards, index_files, previous_version, summary); a missing STUDIO program fails

## Phase 2: User Story 2 - The fold index lists exactly the cards on disk (P1)

**Independent test**: the index's files[] against the top-level *.json of results/validity/.

- [X] T002 [US2] In tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake: hold 1 (FR-002), every files[] item exists under DATA with LF sha256 equal to its sha256; the top-level *.json in results/validity/ other than index.json equal the listed set (fail index_files)

## Phase 3: User Story 1 - The cards are the rendering of the listed files (P1)

**Independent test**: render into WORK and compare with metric-cards/.

- [X] T003 [US1] In tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake: hold 0 (FR-001), run STUDIO studio metrics card --all --results <listed files, "," joined> --markdown WORK/render --overwrite --json with WORKING_DIRECTORY DATA and QT_QPA_PLATFORM=offscreen; every *.md equals the committed page as LF text and the name sets are equal (fail cards)

## Phase 4: User Story 3 - The previous version stays as kept (P2)

- [X] T004 [US3] In tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake: hold 2 (FR-003), git cat-file -e 2f8f8241e^{commit} in ROOT (else "history missing"); git show 2f8f8241e:<path> of previous-untested-1488/index.json and version.json equal DATA's files as LF text (fail previous_version)

## Phase 5: User Story 4 - The summary says only what the cards say (P2)

- [X] T005 [US4] In tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake: hold 3 (FR-004), parse the failing, undetermined and redundancy tables of validity-summary.md; skip dash rows; "relation X" is relations["X"], another field the entry's key; verdict equal as text; redundancy rows need each metric to have a redundancy key; the source result equals the index's source_result for the cited file; E41 standing equals index.json's; "untested U, failing F" from the counts line occurs in version.json superseded_by (fail summary); print "mg3587_validity_cards: OK"

## Phase 6: Planted faults and registration

- [X] T006 Planted mode in tests/evidence/mg3587_validity_cards/mg3587_validity_cards.cmake (FR-006): copy the three governed paths into WORK/planted/<case>/ and run check mode with DATA there; cases cards (one card page number edited), index_files (an unlisted E-99.json), index_files (the listed E-41.json removed), previous_version (version.json edited), summary (a verdict changed), summary (the untested count changed), index_files (one listed sha256 changed in index.json); each must fail naming its hold; print "mg3587_validity_cards_planted: OK (7 of 7)"
- [X] T007 Register evidence.mg3587_validity_cards and evidence.mg3587_validity_cards_planted in tests/evidence/CMakeLists.txt inside if(TARGET midigenesis_ws) (label evidence, TIMEOUT 300, exit-code judged)

## Phase 7: Polish

- [ ] T008 Reconfigure, build, run the two tests and ctest --preset agent-ninja-product; record the results in specs/3587-mg-3587-validity-cards-summary-version/quickstart.md; confirm git status shows no change under docs/lab/engineering/rounds/round6 or metric-cards (FR-005)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 (one file). MVP: US2 and US1 (T001-T003). Hold 1 runs before hold 0 so that the renderer is given only verified files.
