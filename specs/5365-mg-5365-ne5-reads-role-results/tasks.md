# Tasks: NE5' judges a real MG-1134 records folder rightly

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-result-folder.md

**Tests**: written first. They must fail for the stated reason before the code is there. A box is ticked only from a build or test log (tick rule).

**Logs named at the boxes** (2026-12-30, Windows, in `closeout/`, with the start of their sha256):

- red log: `mg5365-red-08c213510e.log` (a67ef033d6e26c3b): `ne5.role_results` 0/23 folders at 08c213510e, before the code; the three older tests pass;
- green log: `mg5365-green-verbose-42e57a88ce.log` (2a2813b889ba3c6e): 24/24 folders, `ne5.lineage_receipts` 54/54, all four tests pass at 42e57a88ce;
- range log: `mg5365-green29-28dd8aec87.log` (cc5600ad7858): 29/29 folders with R-25 to R-29, all four tests pass at 28dd8aec87.

T001, T011 and T012 are texts, which no log proves. The green log tests only one value range of T004, `velocity` (R-23); the range log tests all four.

## Phase 1: Setup

- [x] T001 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: .gitattributes:206 and the README; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: ne5.role_results no. 6482 Passed) Add `tests/oracles/ne5/q10_role/** -text` to .gitattributes, and create tests/oracles/ne5/q10_role/ with README.md (one line per folder: what is true or planted)

## Phase 2: Foundational

- [x] T002 (Red log, green log) Write the test driver tests/oracles/ne5/Q10RoleResults.cmake: lay each case over base/, make song.mid from hex/song.hex, freeze, judge, compare q10, cause, flags, origin counts
  and failures with expected.txt, judge two folders twice and compare the reports byte for byte; register it as `ne5.role_results` in tests/oracles/ne5/Register.cmake

## Phase 3: User Story 1 - A song from role-result answers is rebuilt (P1)

**Independent test**: folders R-01 to R-07, R-20 to R-23 and R-25 to R-29

- [x] T003 [US1] (Red log, green log) Hand-write tests/oracles/ne5/q10_role/base (true folder: bare, fenced and with text around; a stand-in name; no track) and cases R-02 (P+), R-03 (note from nowhere), R-04 (note
  lost), R-05 (tool copy, latest current result of the window), R-06 (tool copy called `model_direct`), R-07 (change by id), R-20 (cut off), R-21 (nested deeper than 32), R-22 (other format name), R-23 (velocity 0)
  with their lines in expected.txt
- [x] T004 [US1] (Range log, R-01 to R-07, R-20 to R-23 and R-25 to R-29) Write tests/oracles/ne5/q10_role_result.cpp (reader and tool copies: "`pitch` 0-127, `start` >= 0, `duration` >= 1, `velocity` 1-127, all whole numbers"), declare it in q10.h, read `window` of a
  receipt in q10_records.cpp, call it in q10_rebuild.cpp, add it to both lists of Register.cmake

## Phase 4: User Story 2 - A check-built answer is not a false record (P1)

**Independent test**: folders R-08 to R-13

- [x] T005 [US2] (Red log, green log) Hand-write cases R-08 (true), R-09 (bytes changed), R-10 (no receipt), R-11 (source `provider`), R-12 (no `from_check`), R-13 (P+)
- [x] T006 [US2] (Green log, R-08 to R-13) Read `from_check` in tests/oracles/ne5/q10_records.cpp and write the rule of contracts/role-result-folder.md in tests/oracles/ne5/q10_classify.cpp

## Phase 5: User Story 3 - The export's overlap rule is known (P1)

**Independent test**: folders R-14 to R-17

- [x] T007 [US3] (Red log, green log; R-24 in the green log only) Hand-write cases R-14 (overlap, two and three notes with one start, chain, touching notes, across two windows), R-15 (end one tick off), R-16 (transform left out), R-17 (engine neighbour), R-24 (one tick apart)
- [x] T008 [US3] (Green log, R-14 to R-17 and R-24) Write the overlap step of data-model.md in tests/oracles/ne5/q10_rebuild.cpp, for role-result folders only, over model, offline and merged notes

## Phase 6: User Story 4 - A record fault stays in its own window (P2)

**Independent test**: folders R-18 and R-19

- [x] T009 [US4] (Red log, green log) Hand-write cases R-18 (bass wire record missing over the piano's bars) and R-19 (set-aside window shortens the note before)
- [x] T010 [US4] (Green log, R-18 and R-19) Read a window's track from `key` in tests/oracles/ne5/q10_records.cpp, use it in `windowOf`, and let the exported notes of set-aside windows take part in the overlap step in
  tests/oracles/ne5/q10_rebuild.cpp

## Phase 7: Polish

- [x] T011 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: the field map has no "not yet fixed") Fill the field map in specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors/contracts/q10-input-records.md: no "not yet fixed", the closed gaps, the limits that stay
- [x] T012 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: tests/oracles/ne5/PROTOCOL.md:52-63) State in tests/oracles/ne5/PROTOCOL.md what was read of the product for this feature, the new rules and that another reader works out the overlap values of R-14 to R-19 and R-24 again
- [ ] T013 That reader's report on the overlap values and on the reading of rule section 4(2); research's word on the latter (not the author)
  2026-12-31: the reader's report is there (C:/GIT/MidiGenesis-tmp/closeout/reads-5365.md, sha256 686d338966). Still missing: research's word on rule section 4(2).
  Until it comes, ruling 385 holds (spec.md, Assumptions).
- [x] T014 (Red log, green log) Red run at the test commit and green run at the tip: `ctest -R "^ne5\."`, with `ne5.lineage_receipts` 54/54 and `ne5.independent_multiset` unchanged (quickstart.md)
- [x] T015 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, sha256 0cc276866c, read at cd0451833d: rows in both lists; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: ne5.role_results no. 6482 Passed) Row for `ne5.role_results` in the generated test lists, in a last commit of its own

## Dependencies

T001, T002 → T003, T005, T007, T009 (one test commit) → T004 → T006, T008 → T010 → T011 to T015. No two code tasks run side by side: they share q10_rebuild.cpp and q10_records.cpp.

## Implementation strategy

User Story 1 alone already lets a song without overlaps, tools' checks and faults be judged. All four come in one change, because AC-1 asks for all.
