# Tasks: Same deep-path archive failure code from client and CLI (MG-1283)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/client-cli-deep-path.md, quickstart.md

## Phase 1: Setup

- [X] T001 Write tests/r6/operator/client/client_archive_deep_path.cmake: planted deep project per side, padded so both target folders have equal absolute length and both TEMP folders are equally deep; run the export through the studio Client and directly through `midigenesis_ws studio export --format archive`; Windows: same exit, `error.code` = `ws.archive.path_too_long` on both, messages contain "characters" and "259" and neither "permission" nor "extracted"; elsewhere both export; print `studio_client_archive_deep_path: OK`; register `cli.studio_client_archive_deep_path` beside the MG-752 client tests

## Phase 2: Foundational

- [X] T002 Add a helper in src/workspace/archive.cpp that, on Windows, returns `ws.archive.path_too_long` with the MG-1282 message when a failing path is at or over 259 characters

## Phase 3: User Story 1 - One code and one plain cause (P1)

**Independent test**: `cli.studio_client_archive_deep_path` passes; MG-752 parity tests unchanged.

- [X] T003 [US1] In exportArchive (src/workspace/archive.cpp) apply the helper to a failing backup snapshot (createBackup) and a failing read-back extraction (inspectArchive) when the deepest path of that step is at or over the limit; short-path failures keep their codes (`ws.store.permission`, `ws.archive.io`)
- [X] T004 (2026-12-24: cli.studio_client_archive_deep_path, cli.archive_deep_path and cli.r6_studio_client_cli_parity Passed in slot-5, testB) [US1] Run the new test, `cli.archive_deep_path` and the MG-752 client parity tests (run deferred to the final test run: new test and cli.archive_deep_path: the feature's own tests passed on 2026-12-12 before main and integ/build-1000 were merged in; not run on the merged tree; the MG-752 parity shards were not run)

## Phase 4: Polish

- [X] T005 Audit row for `cli.studio_client_archive_deep_path` in tests/test-audit.tsv; run `^(governance|docs)\.` (run deferred to the final test run: audit row not written (it needs the ctest listing) and checks not run) (gate 4c review 2026-12-25: audit row AUDIT-02509 exists in tests/test-audit.tsv; cli.studio_client_archive_deep_path and cli.archive_deep_path passed in gate 4c test-product.log; the ^(governance|docs)\. run is covered by the gate's product scope, all passed (decision 96, cycle-time rule 2))

## Dependencies

Needs MG-1282 (code and message). T002 -> T003 -> T004 -> T005; T001 can be written first.

## Phase 5: Convergence

- [X] T006 Remove the later-step reclassification helper (T002, T003) from src/workspace/archive.cpp and narrow US1 scenario 3 and FR-001: it repeated the bound `planExport` had already proved, so it could never act per FR-001, US1/AC3 (partial)

## Phase 6: Convergence

- [X] T007 Show the MG-752 client/CLI parity suite passing in the gate, or record that SC-003 is met by the CI full run only, per SC-003 (partial) (2026-12-25: SC-003 is met by the CI full run only. windows-ci run 51726190600 on main 462811aa3e, whose code is gate 4c's: success, all four shards Passed: cli.r6_studio_client_cli_parity, cli.studio_client_cli_parity.shard2, cli.studio_client_cli_parity.shard3 and cli.studio_client_cli_parity.shard4; all four Passed again in run 51773044665 at c7c7887b3e, which is red as a whole for another test, backlog.cap_0570.ac01. studio.py and studio_roles.cpp changed after c7c7887b3e, so gate 6's own commit still needs a full CI run with these four)

## Gate 4c review (2026-12-25)

- T007: the parity suite (four shards) carries the full label and is not in gate 4c test-product.log, so a gate does not show SC-003; the CI full run does (see T007).
