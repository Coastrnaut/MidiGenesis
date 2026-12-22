# Tasks: Score export keeps or reports every key change (MG-3920)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/report-items.md, quickstart.md
**Feature regex**: `^backlog\.cap_0502\.ac01_musicxml_keeps_tempo_key_or_reports$`
**Touched-area regex**: `^(export\.|musicxml\.|backlog\.cap_0173\.|governance\.gate_core_step_dropped_list)` plus
`musicxml_fidelity_check` (score pins).
**Planted fault**: `silent-key`. **Parent**: specs/2119-mg-2119-exported-midi-or-package-system-persist-part-2-of-2 (phase 2).

## Phase 1: Setup

- [ ] T001 Re-check the goldens: look in tests/fixtures and the tests CMakeLists for committed MusicXML or export-report hashes of
  a song with two key changes in one bar or a same-signature change. Expected: none. Record the result in tasks.md notes.

## Phase 2: User Story 1 - the score keeps or reports each key change (P1)

**Goal**: every key change inside the song is in the score or in the report. **Independent test**: the feature regex.

- [ ] T002 [US1] Write tests/core_standalone/musicxml_keeps_or_reports_check.cpp: a 7-bar 4/4 song with tempo changes on the
  barline of bar 2, inside bar 3 and on the barline of bar 6; key changes at bar 3, two at bar 5 and a same-signature one at bar 6 (D lydian after D major);
  a doubled note and a note over 2 bars. Read the score back with readMusicXml and check every tempo, the bar 3 and bar 5 keys,
  the dropped item at bar 5 and the changed item at bar 6 ("1-based bar"), both copies and the full length. Planted fault
  `silent-key`: the report without its key items is refused. A song with one written change gains no key item.
- [ ] T003 [US1] Register `backlog.cap_0502.ac01_musicxml_keeps_tempo_key_or_reports` in tests/core/CMakeLists.txt
  (mg_test_program, PASS_REGULAR_EXPRESSION "musicxml_keeps_or_reports_check: OK", TIMEOUT 120); add a sorted row to
  tests/governance/gate_core_step/core-step-dropped-tests.tsv if the gate core filter drops it.
- [ ] T004 [US1] In toMusicXml (src/export/package.cpp), after the after-the-last-measure key loop, add `key_change` items per
  data-model.md: `dropped` "replaced by a later key change in bar N" and `changed` "same signature as before; written as no
  change"; track -1, tick = the bar's start; no score byte change.
- [ ] T005 [US1] Build mg_core_tests through the token and run the feature regex; plant the fault in the product (remove the new
  loop) once and see the test fail, then restore.

## Phase 3: Polish

- [ ] T006 Run the touched-area regex and `governance.r6_test_honesty`; add an honesty entry if the new PASS_REGULAR_EXPRESSION
  driver needs one.

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 (one file each step; no parallel work). MVP: Phase 2.
