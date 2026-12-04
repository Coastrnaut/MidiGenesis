# Tasks: RP-174 Source register validator spec

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/validator-cli.md, quickstart.md
**Tests**: research self-checks only (validator `--self-test`, converter `roundtrip`, replay control arm); product tests are specified for engineering, not added here.

## Phase 1: Setup

- [X] T001 Fetch origin/main and export the current registers to out/eng-support/rp174/head-sources.json and out/eng-support/rp174/head-source-register.md; record the revision hash
- [X] T002 Inventory every reader of the register with `git grep` over scripts/, tests/, CMake files and docs/lab tools at origin/main; note the paper register's generator docs/lab/paper/tools/build_sources.py as out of scope

## Phase 2: Foundational

- [X] T003 Write the converter and reader shim in docs/lab/eng-support/tools/rp174_layout.py for both candidate layouts (one file per entry: header.json, sources/S<id>.json, feature-map/MG-<id>.json, excluded.json; JSON Lines: `kind` records, default separators), header `schema_version` 2, LF, final newline, rollback `from-dir` data-equal to the legacy file

## Phase 3: User Story 1 - Layout decision (P1)

**Independent test**: `python -I docs/lab/eng-support/tools/rp174_layout.py roundtrip out/eng-support/rp174/head-sources.json` prints `dir roundtrip equal` and `jsonl roundtrip identical`.

- [X] T004 [US1] Run the roundtrip on the current register and record the line count in docs/lab/eng-support/source-register-validator-spec.md
- [X] T005 [US1] Write the layout decision (four criteria, measured replay numbers), reader table with per-reader change, migration steps, rollback and shim in docs/lab/eng-support/source-register-validator-spec.md

## Phase 4: User Story 2 - Validator rules (P1)

**Independent test**: `python -I docs/lab/eng-support/tools/rp174_validate.py --self-test` exits 0 with every fixture PASS.

- [X] T006 [P] [US2] Implement the rules (id, DOI, arXiv, title plus year warning, header count, feature duplicate, parse error, final newline, conflict markers; markdown duplicate entry, row, row key, broken row, heading, field, conflict marker) and fixtures in docs/lab/eng-support/tools/rp174_validate.py
- [X] T007 [US2] Run the validator on the current register and markdown; record pre-existing findings in docs/lab/eng-support/source-register-validator-spec.md
- [X] T008 [US2] Write the rule table with exact messages, CLI, exit codes, CTest `governance.source_register_duplicates` and fixture list in docs/lab/eng-support/source-register-validator-spec.md

## Phase 5: User Story 3 - Replay (P2)

**Independent test**: re-running docs/lab/eng-support/tools/rp174_replay.py reproduces the summary in the spec document.

- [X] T009 [US3] Implement docs/lab/eng-support/tools/rp174_replay.py (arms S0..S3, M0..M1; scratch object directory; first merge base; new findings versus parents with line numbers removed; id-set agreement with the historic resolution)
- [X] T010 [US3] Run the full replay, write out/eng-support/rp174/replay.json, check the repository object count is unchanged
- [X] T011 [US3] Write the replay section (control fidelity, conflicts per arm, flagged clean merges by rule, agreement) in docs/lab/eng-support/source-register-validator-spec.md

## Phase 6: User Story 4 - Acceptance tests (P3)

- [X] T012 [US4] Write the acceptance test list (name, fixture, expected output) covering every rule plus the clean register and the migration roundtrip in docs/lab/eng-support/source-register-validator-spec.md

## Phase 7: Polish

- [X] T013 Run the forbidden-word and attribution scan over the outputs; run `ctest --preset windows-msvc-release -R "^(governance|docs)\."` if a build tree exists (otherwise record that no product file changed)
- [X] T014 Write specs/rp-174-source-register-validator/status.md

## Dependencies

T001-T003 → US1 and US2 (parallel) → US3 (needs T003, T006) → US4 → Polish. MVP: US1 + US2.

## Parallel example

T006 (validator) and T004 (roundtrip) touch different files and can run together.
