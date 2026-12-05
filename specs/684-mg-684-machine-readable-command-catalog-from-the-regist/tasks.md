# Tasks: Machine-readable command catalog from the registration table

**Input**: Design documents from `specs/684-mg-684-machine-readable-command-catalog-from-the-regist/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/command-catalog.md, quickstart.md
**Tests**: required (test-first). Named tests: core.r6_studio_catalog_schema, cli.r6_studio_help_json,
governance.r6_studio_catalog_docs, governance.r6_studio_catalog_covers_entries, cli.r6_studio_catalog_sufficiency.
Existing suites named as prefixes only (core.r6_studio_*, cli.r6_studio_*) stay green.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Configure the slot (`cmake --preset windows-msvc`) and confirm the Release build of mg_studio_cli, midigenesis_studio_core and midigenesis_ws succeeds before changes
- [X] T002 Create tests/cli/studio/catalog/catalog.cmake registering the check program `r6_studio_catalog_check` (mg_core_tests runner, links mg_studio_cli mg_core) and the five named tests with PASS_REGULAR_EXPRESSION "r6_studio_catalog_check: OK" (cli.* only when TARGET midigenesis_ws, Qt bin on PATH via MG_QT_BIN_DIR, TIMEOUT 600), and add one include line to tests/CMakeLists.txt

## Phase 2: Foundational (blocking)

- [X] T003 Add `CatalogExample` {args, exit, description} and `CatalogInfo` {params, output, outcomes, sideEffect ("read | propose | write | provider", empty = missing), needsConsent, needsBudget, baseRevision ("none | optional | required", default optional), examples (>= 1), deprecated} and the trailing member `CommandRow::catalog` in src/cli/studio_core.h (existing positional rows keep compiling)
- [X] T004 Create src/cli/studio_catalog.h declaring `HostInfo`, `catalogJson`, `catalogForWords`, `catalogDefects`, `catalogMarkdown`, `validateParams` and a stub src/cli/studio_catalog.cpp (empty catalog) so the tests compile and fail; re-configure (glob)

## Phase 3: User Story 1 - Discover every studio command from the CLI (P1) MVP

**Goal**: `studio --help --json` lists every registered command with its full contract on both hosts.
**Independent Test**: core.r6_studio_catalog_schema and cli.r6_studio_help_json.

### Tests (write first, must fail on the stub)

- [X] T005 [US1] Write mode `schema` in tests/cli/studio/catalog/catalog_check.cpp: builtin registry -> command_count equals rows, entries in registration order, every entry complete, catalog validates against docs/cli/schema/studio-catalog.schema.json, exit codes subset of the table with 0/1/2, examples declared exits (Story 1 sc. 1, 2)
- [X] T006 [US1] In mode `schema`, add planted registries with one row missing params, output, side effect or examples -> listed, `complete:false`, missing field named, `catalogDefects` non-empty; planted bad exit code and bad side effect refused (Story 1 sc. 3); a planted deprecated row stays listed with its `deprecated` note and counts in the minor (FR-003); and an in-process params refusal: `studio info --input <missing file> --params {"branch":5}` -> studio.usage.params exit 2 (not 3: the song is never opened) (FR-006)
- [X] T007 [US1] Write mode `help_json <ws> <core> <work>` in tests/cli/studio/catalog/catalog_check.cpp: both hosts exit 0 with envelope command `help` whose result equals in-process `catalogJson` for that host; equal command entries across hosts; group filter for every group; `studio nosuch --help --json` exit 2 studio.usage.unknown_command; `studio --help` text exit 0; write help-ws.json golden to the work dir (Story 1 sc. 1, 4, 5, 6)
- [X] T008 [US1] Create docs/cli/schema/studio-catalog.schema.json (validator subset) describing the catalog document of data-model.md

### Implementation

- [X] T009 [US1] Implement `catalogJson`, `catalogForWords`, `catalogDefects` and `validateParams` in src/cli/studio_catalog.cpp per plan D2 (minor = entry count including deprecated entries, `deprecated` emitted when set, exit-code table, placeholders `{song}` `{outdir}` `{project}` with setup, invalid_params studio.usage.params/2)
- [X] T010 [US1] Fill the catalog records of info, snapshot and do in src/cli/studio_commands.cpp per plan D4 (closed bounded params schemas; `do` requires `command`; side effects read, read, write; base revision optional; one `--json` example each)
- [X] T011 [US1] In src/cli/studio_core.cpp run(): `--help --json` emits the help envelope (or the unknown-command error, exit 2) without opening a song; validate params against the row's schema right after the params object is built (studio.usage.params, exit 2)
- [X] T012 [US1] Build Release and run core.r6_studio_catalog_schema, cli.r6_studio_help_json and the existing core.r6_studio_* / cli.r6_studio_* tests; commit

## Phase 4: User Story 4 - The catalog alone is enough to drive every command (P1)

**Goal**: a catalog-only client reaches 100% on examples and schema-derived invalid inputs.
**Independent Test**: cli.r6_studio_catalog_sufficiency.

- [X] T013 [US4] Write mode `sufficiency <ws> <core> <song> <work>` in tests/cli/studio/catalog/catalog_check.cpp using only the printed catalog: run every example with placeholders filled (project setup from the catalog), compare exit code, validate result against output_schema (Story 4 sc. 1); required-missing and wrong-type invalid inputs via --request expect invalid_params code/exit (sc. 2, 3); print `schema-only ablation: k/n` (sc. 4); run examples on the core host, counting `{project}` examples as skipped (sc. 5)
- [X] T014 [US4] Make the sufficiency test pass (fix any catalog record or params mapping it exposes) in src/cli/studio_commands.cpp / src/cli/studio_catalog.cpp; commit

## Phase 5: User Story 2 - Generated user documentation that cannot go stale (P2)

**Goal**: docs/cli/command-catalog.md is generated and checked.
**Independent Test**: governance.r6_studio_catalog_docs.

- [X] T015 [US2] Write mode `docs <page> [--write]` in tests/cli/studio/catalog/catalog_check.cpp: compare page with `catalogMarkdown`, name the first differing line (Story 2 sc. 1); planted stale page (one extra command in a planted registry) fails (sc. 2); planted page with higher recorded minor refused by --write and left unchanged (sc. 3)
- [X] T016 [US2] Implement `catalogMarkdown` in src/cli/studio_catalog.cpp (host-independent, version line `Catalog version: mg.studio.catalog/1 minor N`, regenerate command in the header)
- [X] T017 [US2] Generate docs/cli/command-catalog.md with the --write mode and add the pointer paragraph to docs/cli/studio-cli.md; run governance.r6_studio_catalog_docs; commit

## Phase 6: User Story 3 - No experiment names an instrument outside the one command table (P2)

**Goal**: coverage check over experiment entries and feature design texts.
**Independent Test**: governance.r6_studio_catalog_covers_entries.

- [X] T018 [P] [US3] Create planted fixtures tests/cli/studio/catalog/planted/experiments.md, prompts.md, ledger.json, id-map.json for cases P1-P5 of plan D6
- [X] T019 [US3] Write mode `covers <repo root> <planted dir> [--report FILE]` in tests/cli/studio/catalog/catalog_check.cpp: planted P1 (unregistered, passed owner) and P2 (`midigenesis bench`) and P5 (feature design text, passed owner) must be defects; P3 planned; P4 clean (Story 3 sc. 2-5); the repository run must have 0 defects and print the summary (sc. 1)
- [X] T020 [US3] Implement the extraction (entries from `^## E[0-9]+`, Features line owners, plan prompt blocks of `## R6-NNN` sections, code spans only, `|` alternatives, word-prefix registration, id map + ledger pending rule, legacy list) in tests/cli/studio/catalog/catalog_check.cpp; run the test; commit

## Phase 7: Polish and verification

- [ ] T021 Merge main (commit at once), re-configure, Release build
- [ ] T022 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_catalog_schema|cli\.r6_studio_help_json|governance\.r6_studio_catalog_docs|governance\.r6_studio_catalog_covers_entries|cli\.r6_studio_catalog_sufficiency)"` gives Total Tests: 5
- [ ] T023 Run the five named tests (below-normal, -j 8, --timeout 900) and the full Release ctest; rerun load timeouts alone
- [ ] T024 Core-release build and tests: skipped (B6, gate covers); record as such
- [ ] T025 Write evidence under .autonomy/evidence/MG-684/<utc>/ (summary.md with command, exit code, log sha256, revision; named-tests.log; full-ctest.log; help-ws.json; covers-report.txt), no user paths
- [ ] T026 Checklist count: `grep -c "\- \[ \]" specs/684-mg-684-machine-readable-command-catalog-from-the-regist/checklists/*.md` prints 0 for each file
- [ ] T027 Final report (P9) to the lead, including the note for concurrent studio-command features

## Dependencies

- Phase 1 -> Phase 2 -> US1 (Phase 3) -> US4 (needs the catalog and params validation) ; US2 and US3 need only Phase 3's catalog functions and can follow in either order -> Phase 7.
- All test modes live in one file (catalog_check.cpp), so its tasks are sequential; T018 (fixtures) is the only [P] task.

## Parallel example

- T018 (planted fixture files) alongside T015/T016 (docs mode and generator).

## Implementation strategy

MVP = US1 (catalog on both hosts). Then US4 (sufficiency acceptance), US2 (page), US3 (coverage). Commit after each phase.
