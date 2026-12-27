# Tasks: ABC text after the end of a tune is not read as notes (MG-4063)

**Input**: specs/4063-mg-4063-abc-text-after-tune/ (spec.md, plan.md, research.md, data-model.md, contracts/abc-tune-end.md,
quickstart.md)

**Tests**: requested by the spec (FR-007): one core case and one command-line test, each with a planted fault.

## Phase 1: Setup

- [x] T001 Re-check the goldens: read the ABC inputs of tests/core_standalone/note_import_check.cpp and tests/cli/mgl_import.cmake and any committed .abc fixture under tests/ (list names first, drop paths with "holdout"); expected: none has a non-empty, non-comment line after an empty line that follows `K:`. Record the result in tasks.md notes (plan §Goldens)
  Note: Done 2026-12-22 (read only): no committed .abc file under tests/ (git ls-files); the ABC strings of note_import_check.cpp, tests/cli/mgl_import.cmake and mgl_decompile_overlap.cmake have no empty line after K:; the ABC writer (src/export/notation_text.cpp:220-243) writes none, so export_text_notation readback is unaffected.

## Phase 2: User Story 1 - Notes after a tune's end are never imported (P1)

**Goal**: the first empty line after `K:` ends the tune; later text is counted and named, never read.
**Independent Test**: note_import_check case checkTextAfterTune and cli.mgl_import_abc_text_after_tune.

- [x] T002 [US1] In src/mgl/abc_reader.cpp (read loop :177-202): test the raw row for emptiness ("nothing but spaces, tabs or a carriage return") before the `%` comment is stripped; when `inTune` and the row is empty, enter the after-the-tune state; in that state skip `%`/`%%` lines as today, refuse `X:` through field('X', ..., true) (same message and line), and count every other non-empty line with countLeftOut("line(s) of text after the tune"); a comment-only row inside the tune stays skipped and does not end it (data-model.md states)
  Note: Done 2026-12-22: abc_reader.cpp read(): afterTune state, empty-row test on the trimmed raw row before the comment strip; X: refused through field('X', ..., true); other lines counted. Built in q-try-9ad061f557 (integ/w1-batch-q-try, built by a77).
- [x] T003 [US1] Add checkTextAfterTune() to tests/core_standalone/note_import_check.cpp and call it from MG_TEST_MAIN: (a) the US1/1 tune (`X:1 T:T M:4/4 L:1/4 K:C`, `C D E F | G4 |]`), an empty line, `Learned at the old band`: 5 notes and one note "1 line(s) of text after the tune left out, first in line 8"; (b) the same with CRLF line ends: same result; (c) the tune with `% a remark` between two music lines: all notes read; (d) several text and empty lines after the end, with a `T:Another title` line and a `%%` line among them: the text count includes the `T:` line, not the `%%` line, the title stays "T", and the first line is named; (d2) an empty line inside the header before `K:`: read as today; (e) an empty line straight after `K:`: refused "the tune has no notes"; (f) planted `text-as-notes`: a note table with the ten extra notes (e a e d a e d b a d) fails the 5-note comparison
  Note: Done 2026-12-22: checkTextAfterTune() cases (a)-(f); passes in backlog.cap_0220.ac01_abc_json_import_via_mgl from q-try-9ad061f557 (integ/w1-batch-q-try, built by a77).
- [x] T004 [US1] Write tests/cli/mgl_import_abc_end.cmake (pattern of tests/cli/mgl_import.cmake): import the US1/1 file with `midigenesis mgl import --out --project`, exit 0, output names "1 line(s) of text after the tune left out, first in line 8"; `mgl compile` of the plan prints "notes=5 "; the same tune with no text gives the same plan text as the tune with text; planted `text-as-notes`: the verdict function given "notes=15 " fails; print "mgl_import_abc_end: OK"
  Note: Done 2026-12-22: tests/cli/mgl_import_abc_end.cmake; passes (mgl_import_abc_end: OK) with the q-try-9ad061f557 (integ/w1-batch-q-try, built by a77) binaries and a writable work folder.

## Phase 3: User Story 2 - A file with several tunes follows the documented rule (P2)

**Goal**: a second `X:` after the end is refused with its line and nothing is written.
**Independent Test**: the two-tune cases of T005.

- [x] T005 [US2] In tests/cli/mgl_import_abc_end.cmake: a tune, an empty line and `X:2 ...` and a tune, an empty line, a text line and `X:2 ...`: each exits 4 (the refusal code of tests/cli/mgl_import.cmake:45), the output has "a second tune starts here; import one tune per file" and the line of `X:2`, and neither --out nor --project file exists
  Note: Done 2026-12-22: the two X:2 inputs are refused with exit 4 and the line of X:2, no file written (same run).
- [x] T006 [US1] [US2] Register `cli.mgl_import_abc_text_after_tune` in tests/mgl/CMakeLists.txt beside cli.mgl_import (`-DEXE=$<TARGET_FILE:midigenesis>`, `-DDIR=${MG_MGL_OUT}/import_abc_end`, PASS_REGULAR_EXPRESSION "mgl_import_abc_end: OK", TIMEOUT 120)
  Note: Done 2026-12-22: registered as cli.mgl_import_abc_text_after_tune; ctest -N in q-try-9ad061f557 (integ/w1-batch-q-try, built by a77) lists it. The pool run from the read-only folder fails only because the work folder there cannot be written; the same command with a writable DIR passes.

## Phase 4: Polish

- [x] T007 [P] In docs/mgl/README.md, the `import` paragraph: add one sentence "An ABC tune ends at the first empty line after K:; text after it is left out with a note, and a second X: is refused" and name specs/4063-mg-4063-abc-text-after-tune/contracts/abc-tune-end.md
  Note: Done 2026-12-22: docs/mgl/README.md import paragraph sentence naming contracts/abc-tune-end.md.
- [x] T008 Build mg_core_tests and midigenesis through the build token (targets only); run `^(backlog\.cap_0220\.ac01_abc_json_import_via_mgl|cli\.mgl_import|cli\.mgl_import_abc_text_after_tune)$` and the touched-area regex `mgl_import|note_import|abc` through the test token; plant the product fault once (the empty-line end switched off in abc_reader.cpp), see both new checks fail, restore, rebuild, rerun; run governance.r6_test_honesty and add an honesty entry for the new script if it reports one; record outcomes in tasks.md notes
  Note: Done 2026-12-22: clean run from q-try-9ad061f557 (backlog.cap_0220.ac01 passed; cli.mgl_import and cli.mgl_import_abc_text_after_tune pass with a writable work folder; the read-only folder blocks only the work folder). Planted product fault (the empty-line end switched off, MG_PLANT_4063) in the slot-5 build of plant/recheck-import-1 92d62c1d3e (one temporary commit on 083f2c1e21 putting each fault behind an environment switch; never merged); logs plant_*.log: backlog.cap_0220.ac01 failed at note_import_check.cpp:320 and cli.mgl_import_abc_text_after_tune failed; the other ids' tests passed; with no switch all 4 passed. The patch is not on this branch (reverted by leaving the plant branch). governance.r6_test_honesty asked for an entry; added at 083f2c1e21.

## Dependencies

T001 -> T002 -> T003, T004 (T004 after T002 only) -> T005 -> T006 -> T007 [P] -> T008.

## Parallel Example

T007 (doc) can be written beside T003/T004 (different files).

## Implementation Strategy

MVP is User Story 1 (T002-T004, T006); User Story 2 adds two refusal cases to the same script; one build and one test run
at the end (T008).

## Phase 5: Convergence

- [X] T009 Refuse a tune that ends before any music with the line of the empty line after `K:` (today "the tune has no notes" is given at the place where reading stops, src/mgl/abc_reader.cpp:760, the last line of the file), and check the line in checkTextAfterTune() case (e) per FR-001 (partial)
- [X] T010 Add the remaining edge cases to checkTextAfterTune(): a line of only spaces and tabs after the tune ends it; a tune followed only by empty lines gives no text note; a `%` comment line after the end is not counted as text per spec Edge Cases and FR-002 (partial). T009 and T010 run 2026-12-24 in slot-6 at c93af93fd8: backlog.cap_0220.ac01_abc_json_import_via_mgl (cases e, e2, e3, e4), cli.mgl_import, cli.mgl_import_abc_text_after_tune and cli.group5_midi_export_e2e Passed (C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log)
