# Tasks: Origin records for references and licence labels in the ledger (MG-2151)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reference-command.md

**Test regex**: `^backlog\.cap_0519\.` (new) plus the rerun `^governance\.r6_ledger_cpp_`

**Split**: none (no GUI).

## Phase 1: Setup

- [x] T001 Read tools/ledger/main.cpp (~205-262 writesLedger and runCommand, ~362 kCommands), tools/ledger/ledger.h (loadLedger, saveLedger, holdLedgerLock), tools/ledger/validate.cpp (~422-445 optional blocks), tools/ledger/CMakeLists.txt and tests/ledger_cpp/CMakeLists.txt with one existing cmake -P driver (negative.cmake)

## Phase 2: Foundational

- [x] T002 Create tools/ledger/references.h/.cpp with `referenceViolations(const Value& doc)` (empty when there is no `references` key) and the field rules of data-model.md: "obtained_on (YYYY-MM-DD, a real date)", all five origin fields "non-empty", kind "one of dataset | paper | soundfont | library | other", the forbidden values, contacts and the "unrecorded" form of the spec (session 2026-12-31); add references.cpp to `mg_ledger_lib` in tools/ledger/CMakeLists.txt

## Phase 3: User Story 1 - Saved only with origin (P1)

- [x] T003 [US1] In references.cpp implement `cmdReference` add: parse flags, check every rule before loading for write; refusals print `ledger.reference.<code>: <reason naming the field>` on stderr and exit 2 without calling saveLedger; on success load, append `{id, kind, title, labels:[{licence, origin}]}` to `references` (create the block if absent), saveLedger
- [x] T004 [US1] Implement relabel (unknown id → ledger.reference.unknown; appends a label with its own origin, earlier labels kept) and list (`--json` prints the block canonically; plain text one line per reference with the current label and origin)
- [x] T005 [US1] tools/ledger/main.cpp: add "reference" to kCommands, dispatch to cmdReference, and make `writesLedger` true for `reference add` and `reference relabel` only
- [x] T006 [US1] tools/ledger/validate.cpp: after the path_repins block, when `d_.find("references")`, append `referenceViolations(d_)`; no change when the key is absent
- [x] T007 [US1] Create tests/ledger_cpp/references.cmake: copy a minimal fixture ledger into SCRATCH (git init), then complete add exits 0 and list --json shows it; no origin flags, and each of the 5 origin fields empty, a bad date ("2026-02-30"), a forbidden value and a bad kind each exit 2 with the named code and an unchanged file hash; duplicate id refused; relabel keeps both labels; a planted ledger whose label lacks `recorded_by` makes `validate` fail naming the id and field; `validate` on the untouched fixture (no `references`) prints no reference message and exits as before (the byte-for-byte old-route proof is the rerun of governance.r6_ledger_cpp_validate_diff in T009); prints "references.cmake: all reference checks behave"
- [x] T008 [US1] Register in tests/ledger_cpp/CMakeLists.txt: `add_test(NAME backlog.cap_0519.ac01_record_origin_datasheet_reference_li COMMAND ${CMAKE_COMMAND} "-DMG_LEDGER=$<TARGET_FILE:mg_ledger>" "-DREPO=${PROJECT_SOURCE_DIR}" "-DSCRATCH=${CMAKE_BINARY_DIR}/ledger_cpp/references" -P "${_mg_ledger_dir}/references.cmake")`, PASS_REGULAR_EXPRESSION "references.cmake: all reference checks behave", LABELS "governance;ledger_cpp", TIMEOUT 300

## Phase 4: Polish

- [x] T009 Re-configure; build mg_ledger through the build token; run `^backlog\.cap_0519\.` and `^governance\.r6_ledger_cpp_` (the validate/record/set/lint case sets must still match byte for byte); the real `.autonomy/ledger.json` is never written by the test

## Dependencies

T007 and T008 come first in their own commit (red), then T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009.
