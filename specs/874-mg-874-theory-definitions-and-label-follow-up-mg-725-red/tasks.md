# Tasks: Theory definitions and label follow-up (version 2)

**Input**: spec.md, plan.md, data-model.md, research.md, contracts/v2-fixture-tool.md, quickstart.md
**Tests**: requested by the spec (FR-017): both checks are written first and fail before the files exist.

## Phase 1: Setup

- [x] T001 Record the version 1 baselines (definitions sha256, version 1 manifest sha256, counts of `we-*` and `hn.*` labels) in specs/874-mg-874-theory-definitions-and-label-follow-up-mg-725-red/plan.md Known issues

## Phase 2: Foundational (tests first)

- [x] T002 Add the `check-v2 [--self-test]` action skeleton (fails while version 2 is missing) to scripts/experiments/validity.py and register CTest `governance.r6_theory_definitions_v2` (`python -I ... theory check-v2 --self-test`, label governance) in tests/governance/CMakeLists.txt
- [x] T003 [P] Write tests/r6/theory/fixtures_v2_load_check.cpp (every `*.notes.json` via `voicedPassageFromNotes`, labels schema `mg.theory.fixture_label/2`, `definitions_version` 2, `expected` and `expected_absent` rules disjoint, at least one non-empty for `we-*`/`hn.*`, file count = manifest; prints `r6_theory_fixtures_v2_load_check: OK notes=<n> labels=<n>`) and register `core.r6_theory_fixtures_v2_load` in tests/core/CMakeLists.txt
- [x] T004 Build mg_core_tests and record that both new tests fail before the version 2 files exist (.autonomy/evidence/MG-874/red-first.log)

## Phase 3: User Story 1 - version 2 definitions (P1)

**Goal**: one change-log entry and one section per deferred item. **Independent test**: `governance.r6_theory_definitions_v2`.

- [x] T005 [US1] Write docs/lab/engineering/rounds/round6/contracts/theory-definitions-v2.md: header (version 2, base version 1 path and sha256, readers), change log C1-C13 (id, source finding, section, fixtures, implementation `pending` or `n/a`), sections V1-V13 with the rule text of FR-003-FR-015 (incl. `no_upper_pair` and the reason order)
- [x] T006 [US1] Implement check-v2 definitions checks in scripts/experiments/validity.py: version 1 definitions and manifest sha unchanged, version 2 sha equals the manifest, C1-C13 each with a section, `no_upper_pair` named, dispositions rows citing `theory-definitions-v2.md`
- [x] T007 [US1] Add one disposition row per deferred finding to docs/lab/engineering/rounds/round6/redteam/mg-725-dispositions.md (FR-018)
- [x] T008 [US1] Implement the self-test mutations (one changed byte, removed change-log entry, `no_upper_pair` removed, a label with a rule in both lists) in scripts/experiments/validity.py

## Phase 4: User Story 2 - version 2 labels (P1)

**Goal**: the 139 labels make the scoring rule meaningful. **Independent test**: `core.r6_theory_fixtures_v2_load` plus check-v2.

- [x] T009 [US2] Implement `theory write-v2` relabelling in scripts/experiments/validity.py: 31 worked examples (`expected_absent` = family minus `expected`, `rules_not_applicable` over the located rules in the order `no_upper_pair`, `no_chord_map`, `no_key`, `no_phrase_end`), 108 hard negatives (drop double listing, keep version 1 `rules_not_applicable`), `base_label_sha256`, `changes`, v2 `definitions_sha256` top level and per finding
- [x] T010 [US2] Write the corrected `we-10c.notes.json` (`bass_pc` = sounding bass at each span onset) and `case_v2: "cd.pac_chord_tone_top"` on the two `cd.pac_appoggiatura` labels in the write-v2 path of scripts/experiments/validity.py
- [x] T011 [US2] Write the manifest (schema `mg.theory.fixture_manifest/2`: definitions v1/v2, `base_manifest_sha256`, files, `set_sha256`, counts) and the byte-for-byte regeneration check in scripts/experiments/validity.py

## Phase 5: User Story 3 - new passages (P2)

**Goal**: 17 constructed passages pin the new and clarified rules. **Independent test**: `core.r6_theory_fixtures_v2_load`.

- [x] T012 [US3] Add the 17 new passages as data tables (notes + label by construction) to scripts/experiments/validity.py: `cd.pac_appoggiatura_nct`, `lt.tied_into_i`, `sv.prepared_unresolved`, `sv.prepared_resolved`, `vc.crossed_whole`, `vc.crossed_restruck`, `hn.lt_retardation`, `hn.seventh_suspended`, `lt.passing_away`, `cd.top_rest`, `pf.crossed_pop`, `pf.beat_2_5`, `hn.fifths_ornamented`, `multi.octaves_and_fifths`, `dp.similar`, `hn.dp_contrary`, `sp.rest_in_run`
- [x] T013 [US3] Check in check-v2 that every change-log fixture exists with notes and a version 2 label (scripts/experiments/validity.py)
- [x] T014 [US3] Run `theory write-v2` and commit tests/r6/theory/fixtures-v2/**

## Phase 6: Polish

- [x] T015 Run check-v2 --self-test, the five quickstart tests and the version 1 diff check; write logs with command, exit code, sha256 and revision under .autonomy/evidence/MG-874/
- [x] T016 Privacy scan (no user paths, no personal data) of every new file; record in .autonomy/evidence/MG-874/privacy.log
- [x] T017 Record checklist counts (0 unchecked) and governance/docs ctest run in .autonomy/evidence/MG-874/

## Dependencies

T001 -> T002/T003 -> T004 -> US1 (T005-T008) -> US2 (T009-T011) -> US3 (T012-T014) -> Polish. US2 and US3 share validity.py, so they run in order; T003 is parallel with T002.

## Implementation strategy

MVP: US1 (definitions and dispositions). Then labels, then new passages; one write-v2 run produces the whole set.
