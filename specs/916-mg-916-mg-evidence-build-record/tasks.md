# Tasks: mg_evidence build freeze/check and the CLI reference target (MG-916)

**Input**: Design documents from `specs/916-mg-916-mg-evidence-build-record/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/build-cli.md, quickstart.md
**Tests**: requested (SC-001..004: evidence.r7_build_record; governance.r6_evidence_build_record unchanged).
**Precondition**: implementation after MG-915's runner_checks (evidence-build check) is on the branch.

## Phase 1: Setup

- [X] T001 Confirm tools/evidence/runner_checks.h (MG-915) exposes the evidence-build check for a bin root and the record; confirm proc.h runGit returns exit code and stdout bytes
- [X] T002 [P] Write the planted-repository helper in tests/evidence/build_record/build_record.cmake (git init with core.autocrlf false, commit helper, record writer mirroring tests/r6/evidence_build/planted.py, ledger and preconditions writers; synthetic hash file at tests/fixtures/r6/holdout/sealed.sha256 inside the planted repo only)

## Phase 2: Foundational

- [X] T003 Implement the build-input rule, record_problems (RECORD_FIELDS, CONFIG_FIELDS, configurations exactly release, core-release, fp-fast-probe), required ids and check_ids (revision cache) in tools/evidence/build_record.h and tools/evidence/build_record.cpp
- [X] T004 [P] Add docs/cli/schema/evidence-build-check.schema.json and evidence-build-freeze.schema.json (outcome enums as data-model.md)
- [X] T005 Register `build` with one line in tools/evidence/commands.h and tools/evidence/commands.cpp and add the source lines to tools/evidence/CMakeLists.txt

## Phase 3: User Story 1 - Record checks (P1) MVP

**Goal**: the three checks equal evidence.py build-check.
**Independent test**: evidence.r7_build_record MODE check (>=12 planted cases, every outcome).

- [X] T006 [US1] Add the check cases to tests/evidence/build_record/build_record.cmake comparing outcome and problems with evidence.py (live when Python is present, else pinned expectations in tests/evidence/build_record/expected.json); register evidence.r7_build_record in tests/evidence/CMakeLists.txt
- [X] T007 [US1] Implement check record (proc.h refuses a literal %, so `git log --name-only --pretty=oneline --no-abbrev-commit SC..HEAD` replaces `--format=%H`: a line starting with 40 hex and a space or line end is a commit; history_missing), check after-products and check configurations (absolute paths, fp and Qt split, one compiler, bin_root layout, parser decisions, runner check when the local bin root exists) in tools/evidence/build_record.cpp
- [X] T008 [US1] Implement `build check <which>` in tools/evidence/build_commands.cpp (pre_freeze without a record; exit 5 for invalid JSON, 3 for a missing ledger; text line `evidence build <check>: OK`)

## Phase 4: User Story 2 - Check-only freeze verdict (P1)

**Goal**: precondition verdict equal to evidence.py; the build path refused.
**Independent test**: evidence.r7_build_record MODE freeze (four outcomes plus the refusals).

- [X] T009 [US2] Add the freeze cases (preconditions_ok, refused_commit_not_on_main, refused_preconditions, refused_parser_inputs, missing --check-only exit 2, --rebuild/--rehearse exit 2, unknown commit exit 2) to tests/evidence/build_record/build_record.cmake
- [X] T010 [US2] Implement freeze_preconditions and parser_problems (read at the commit with git show; local `main` ref) and `build freeze --check-only` in tools/evidence/build_record.cpp and tools/evidence/build_commands.cpp

## Phase 5: User Story 3 - cli.md target (P2)

**Goal**: cli.md from the catalog generator, byte-identical to evidence.py cli-reference write.
**Independent test**: generator check on the committed cli.md plus the byte comparison in evidence.r7_build_record.

- [X] T011 [US3] Implement renderCliReference in src/cli/studio_cli_reference.cpp (text as evidence.py render_cli_reference, LF) with its declaration in src/cli/studio_core.h
- [X] T012 [US3] Add mode `cli_reference <path> [--write]` to tests/cli/studio/catalog/catalog_check.cpp (envelope keys from the in-process `studio --help --json` envelope) and the cli.md step plus written-file line in the catalogs class of cmake/goldens_update.cmake
- [X] T013 [US3] Add the byte comparison (generator output vs `evidence.py cli-reference write` into a scratch root, when Python and midigenesis_ws exist) to tests/evidence/build_record/build_record.cmake

## Phase 6: Polish

- [X] T014 Write specs/916-mg-916-mg-evidence-build-record/equivalence.md (oracle commands, planted inputs, verdicts, known differences, path-map row proposal)
- [X] T015 Run `^(evidence\.r7_build_record|governance\.r6_evidence_build_record)$` and `^(governance|docs)\.` through the build token

## Dependencies

- T001 before all; T003 before US1 and US2; US1 and US2 share build_record.cpp and build_commands.cpp (sequential); US3 independent (src/cli and the catalog check).

## Parallel opportunities

- T002 and T004; US3 (T011-T013) beside US1/US2.

## Implementation strategy

- MVP: US1 record checks; then US2 verdict; US3 cli.md; equivalence log last.
