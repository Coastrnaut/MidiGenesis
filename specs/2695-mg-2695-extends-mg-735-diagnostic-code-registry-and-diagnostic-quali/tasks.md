# Tasks: Diagnostic messages name the offending text (MG-2695)

**Input**: spec.md, plan.md, research.md, contracts/messages.md
**Tests**: requested by the ledger (backlog.r8_422.ac01..ac03, each with a planted fault).

## Phase 1: Setup

- [ ] T001 Record the before Q3 rates of the thirteen codes from tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md in specs/2695-mg-2695-extends-mg-735-diagnostic-code-registry-and-diagnostic-quali/evidence/before-after.md

## Phase 2: Foundational

- [ ] T002 Add the test program tests/mgl/core_standalone/mgl_diag_messages_mg2695_check.cpp (subcommands ac01, ac02, ac03, each with its planted fault) and register backlog.r8_422.ac01..ac03 in tests/mgl/CMakeLists.txt

## Phase 3: User Story 1 - unknown key mode named as written (P1)

**Independent test**: backlog.r8_422.ac01

- [ ] T003 [US1] unknown_scale message names the KEY/SCALE token in text spelling (`in KEY D_NOSUCHMODE`, `in SCALE X`) in src/mgl/semantic.cpp, and `in MODULATE A_X` in src/mgl/harmony.cpp; first quote stays the stored scale
- [ ] T004 [US1] Document the message contract the unknown_scale fix-it reads (quote 0 = stored scale) in src/mgl/fixits.cpp, same commit as T003; fix-it output unchanged

## Phase 4: User Story 2 - low-quality messages name the offending text (P1)

**Independent test**: backlog.r8_422.ac02 and core.r6_mgl_diag_quality

- [ ] T005 [P] [US2] cadence_mismatch adds `(CADENCE <TYPE>)` in src/mgl/harmony.cpp
- [ ] T006 [P] [US2] bad_enum quotes the token as written in src/mgl/parser.cpp
- [ ] T007 [P] [US2] lexer: invalid_escape quotes the escape text, non_ascii quotes the character and `U+XXXX`, unterminated_string quotes "up to 64 bytes" of source (cut on a code-point boundary, then `...`), word_too_long quotes "up to 256 bytes" in src/mgl/lexer.cpp
- [ ] T008 [P] [US2] jsonschema const/enum/pattern quote the JSON value ("at most 64 bytes, then `...`") in src/mgl/schema.cpp
- [ ] T009 [P] [US2] ppq_indivisible starts `METER n/d:` in src/mgl/timeline.cpp; tx.schema.version appends `; got <value>` in src/mgl/transaction.cpp
- [ ] T010 [P] [US2] too_many_tracks names every track left without a channel ("up to 8, then `and N more`"), one diagnostic as before, in src/mgl/arrangement.cpp
- [ ] T011 [US2] Regenerate tests/resources/generated/engineering/rounds/round6/mgl-diagnostic-quality.md (`mg_core_tests r6_mgl_diag_quality <root> --write`) and resources/mgl/diagnostics.json with its resources/MANIFEST.json digest (`mg_core_tests r6_mgl_diag_registry_fresh <root> --write`)

## Phase 5: User Story 3 - no_effect emission proven (P2)

- [ ] T012 [US3] ac03 subcommand validates the census no_effect seed plan and fails when the warning is absent (planted: the diagnostic filtered out) in tests/mgl/core_standalone/mgl_diag_messages_mg2695_check.cpp

## Phase 6: Polish

- [ ] T013 Build mg_core_tests and midigenesis; run `^(backlog\.r8_422\.|core\.r6_mgl_diag_|governance\.r6_mgl_diag_registry_fresh)` plus the MGL, fix-it and cli mgl suites; fix any test that quotes an old message and name it in evidence/before-after.md
- [ ] T014 Write the after Q3 rates and the changed goldens (old and new value) into evidence/before-after.md

## Dependencies

T001, T002 first; T003-T010 independent of each other (different files, except T003/T005 share harmony.cpp); T011 after T003-T010; T012 with T002; T013-T014 last.

## Implementation strategy

MVP is US1 (AC-1). US2 and US3 complete the id; all land before the hand-back.
