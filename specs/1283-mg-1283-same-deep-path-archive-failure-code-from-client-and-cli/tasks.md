# Tasks: Same deep-path archive failure code from client and CLI (MG-1283)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/client-cli-deep-path.md, quickstart.md

## Phase 1: Setup

- [X] T001 Write tests/r6/operator/client/client_archive_deep_path.cmake: planted deep project per side, padded so both target folders have equal absolute length and both TEMP folders are equally deep; run the export through the studio Client and directly through `midigenesis_ws studio export --format archive`; Windows: same exit, `error.code` = `ws.archive.path_too_long` on both, messages contain "characters" and "259" and neither "permission" nor "extracted"; elsewhere both export; print `studio_client_archive_deep_path: OK`; register `cli.studio_client_archive_deep_path` beside the MG-752 client tests

## Phase 2: Foundational

- [X] T002 Add a helper in src/workspace/archive.cpp that, on Windows, returns `ws.archive.path_too_long` with the MG-1282 message when a failing path is at or over 259 characters

## Phase 3: User Story 1 - One code and one plain cause (P1)

**Independent test**: `cli.studio_client_archive_deep_path` passes; MG-752 parity tests unchanged.

- [X] T003 [US1] In exportArchive (src/workspace/archive.cpp) apply the helper to a failing backup snapshot (createBackup) and a failing read-back extraction (inspectArchive) when the deepest path of that step is at or over the limit; short-path failures keep their codes (`ws.store.permission`, `ws.archive.io`)
- [ ] T004 [US1] Run the new test, `cli.archive_deep_path` and the MG-752 client parity tests (run deferred to the final test run: new test and cli.archive_deep_path: the feature's own tests passed on 2026-12-12 before main and integ/build-1000 were merged in; not run on the merged tree; the MG-752 parity shards were not run)

## Phase 4: Polish

- [ ] T005 Audit row for `cli.studio_client_archive_deep_path` in tests/test-audit.tsv; run `^(governance|docs)\.` (run deferred to the final test run: audit row not written (it needs the ctest listing) and checks not run)

## Dependencies

Needs MG-1282 (code and message). T002 -> T003 -> T004 -> T005; T001 can be written first.

## Phase 5: Convergence

- [ ] T006 Make the later-step reclassification reachable and test it, or remove it and narrow US1 scenario 3: `stepFailure` in src/workspace/archive.cpp recomputes the bound that `planExport` already proved to be under 259, so after a passed check it never returns `ws.archive.path_too_long` (it needs the real length of the failing path) per FR-001, US1/AC3 (partial)
