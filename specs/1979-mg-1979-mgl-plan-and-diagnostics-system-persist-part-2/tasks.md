# Tasks: CRLF and LF MGL files compile to the same song (MG-1979)

**Input**: specs/1979-mg-1979-mgl-plan-and-diagnostics-system-persist-part-2/ (plan.md, spec.md, research.md, data-model.md, contracts/line-endings.md)

**Tests**: requested by the ledger acceptance (`mgl.crlf_compile_equal`).

**Feature CTest regex**: `^(mgl\.crlf_compile_equal|core\.r6_mgl_version_corpus|mgl\.fix_.*|cli\.r6_mgl_validate_fix_json)$`;
touched areas: the MGL suite (src/mgl/fixits.cpp changed) and `ctest --preset agent-ninja-product` (tests/ and CMake change).

**Planted faults** (run once each, record the failing case in research.md, revert):
- F1: src/mgl/lexer.cpp counts `\r` as a column (no visible effect: the LF of the same line break sets the column back, see T011).
- F2: `lineStart` in src/mgl/fixits.cpp counts only `\n` again → case fixes fails on the CR-only form.
- F3: `fixUnclosed` inserts `"}\n"` into a CRLF file → case fix_line_ending fails.

## Phase 1: Setup

- [X] T001 [P] Create tests/fixtures/mgl/mg1979/ with at least 8 LF plans with planted diagnostics: a lexer error
  (unterminated string), a parser error (unclosed block, which offers a fix), a missing header (offers a fix), a semantic
  error, a semantic warning, a lint error, a lint warning, a diagnostic on the last line without a line ending (reader tick02, 2026-12-24: tests/fixtures/mgl/mg1979/, 9 plans)
- [x] T002 (gate 32, run 20261230T231236Z at cd0451833d, C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log, sha256 a8c23d45e4: mgl.crlf_compile_equal no. 5392 Passed;
  independent reader: yes once an amendment says that no honesty entry is needed, C:/GIT/MidiGenesis-tmp/closeout/reads-g34c.md, sha256 81016a0246, read at cd0451833d; amendments/001.md says it since f7918d674d) Create tests/core_standalone/mgl_crlf_compile_equal_check.cpp skeleton: forms LF, CRLF ("every `\n` -> `\r\n`"),
  CR ("every `\n` -> `\r`"), mixed ("line i ends with `\n`, `\r\n`, `\r` in turn (i mod 3)"); register
  `mgl.crlf_compile_equal` in tests/mgl/CMakeLists.txt (args: tests/fixtures/mgl/compile, valid, mg1979 and
  tests/r6/mgl/versions/docs, whose songs tests/r6/mgl/versions-v3/manifest.json lists; PASS_REGULAR_EXPRESSION "mgl_crlf_compile_equal_check: OK", TIMEOUT 600) and add its
  honesty entry to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [X] T003 In src/mgl/fixits.cpp make `lineStart` count a break at `\r\n`, `\n`, and `\r` not followed by `\n`, and
  `lineEnd` return the offset of the first `\r` or `\n` that starts a break (so a CRLF line end excludes the `\r`) (reader tick02, 2026-12-24: src/mgl/fixits.cpp:48-60)
- [X] T004 In src/mgl/fixits.cpp add a helper giving the text's line ending ("`\r\n` when the edited text's first line
  break is `\r\n`, else `\n`") and use it for the inserted lines in `fixUnclosed` and `fixMissingHeader` (reader tick02, 2026-12-24: src/mgl/fixits.cpp:72, :320, :358)

## Phase 3: User Story 1 - same song (P1) MVP

**Independent test**: `mgl.crlf_compile_equal` cases song, format, ai_reply

- [X] T005 [US1] Case song: for every valid plan in the corpus (at least 12) and every form, `parseAny` then `compile`
  with seed 1; `compositionSha256` and `writeSmf` bytes equal the LF form's; the case fails unless at least 12 plans compiled (SC-001); JSON plans in
  tests/fixtures/mgl/valid take part in this case only (their diagnostics carry pointers, not lines) (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)
- [X] T006 [US1] Case format: `formatText` of every form equals that of LF (LF output) (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)
- [X] T007 [US1] Case ai_reply: `orch::extractMgl` on a fixed reply string (fenced and header-line forms) in each line
  ending gives text that compiles to the LF song; the extracted text keeps its carriage returns (stored text unchanged) (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)

## Phase 4: User Story 2 - same diagnostics and fixes (P1)

**Independent test**: cases diagnostics, fixes, fix_line_ending

- [X] T008 [US2] Case diagnostics: `checkPlan` plus `lintPlan` on every mg1979 plan in each form; (code, severity,
  message, line, column) lists are equal to LF; the case fails unless at least 8 planted plans gave diagnostics (SC-002) (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)
- [X] T009 [US2] Case fixes: for each offered fix, applying it to each form and then making the endings LF equals the LF result (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)
- [X] T010 [US2] Case fix_line_ending: the CRLF form with a fix applied contains no bare `\n`; the LF form's fixed text is
  byte-equal to the result before this feature (golden string in the test) (reader tick02, 2026-12-24: mgl.crlf_compile_equal Passed)

## Phase 5: Polish

- [x] T011 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-low-6.fixed-705ae3b724.md, sha256 705ae3b724, MG-1979 row of part 2, read at 0b51f0c4cf; gate 38, run 20261231T112840Z at 61ca852466, C:/GIT/MidiGenesis-tmp/evidence-backup-g38/test-product.log, sha256 29e855712c: mgl.crlf_compile_equal no. 5416, mgl.fix_* no. 5212 and 5214 to 5217, cli.r6_mgl_validate_fix_json no. 4220, core.r6_mgl_version_corpus no. 429 Passed; plants: plant-MG-1979-n041.log, plant-MG-1979-n042.log, plant-MG-1979-F3-new-case-2.log) Run the existing fix tests (`mgl\.fix_.*`, `cli\.r6_mgl_validate_fix_json`) and the version corpus to show LF
  results unchanged (SC-003); planted faults F1-F3, recorded and reverted
  Amended 2026-12-31: F1 can't be seen. The LF of the same line break sets the column back before anything reads it
  (C:/GIT/MidiGenesis-tmp/closeout/plants-results.md, note 2; plant-MG-1979-n041.log). So no case fails, and none is missing. F2 was red in
  mgl.crlf_compile_equal (plant-MG-1979-n042.log), F3 with its new case (plant-MG-1979-F3-new-case-2.log); these two are the proof. Not shown by a
  planted fault: that the diagnostics case notices a wrong column after a lone CR. The proposal F1b would show it and waits for the owner.
- [X] T012 Run the feature regex and touched-area tests through the test token (reader tick02, 2026-12-24: gate 2 test-product.log, mgl.crlf_compile_equal, mgl.fix_*, cli.r6_mgl_validate_fix_json, core.r6_mgl_version_corpus Passed)

## Dependencies

T001-T002 first; T003-T004 before US2; US1 needs only T002 (no product change) and can run first; Phase 5 last.

## Implementation strategy

US1 is the MVP proof; US2 brings the fix helpers in line with the reader.
