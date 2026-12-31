# Tasks: Public texts say what is true about private parts (MG-4342)

**Input**: Design documents from `specs/4342-mg-4342-private-texts/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 1 - read what private means (P1)

**Independent test**: `ctest -R "^private\.docs"`

- [x] T001 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: tests/core_standalone/private_docs_check.cpp; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6421 Passed) Test `private.docs` in `tests/core_standalone/private_docs_check.cpp`: required and forbidden sentences on each page, and no old promise on any public page; PF: the old sentence
- [x] T002 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the four pages and the threat register are read by private.docs; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6421 Passed) `docs/guides/privacy-security.md`, `docs/guides/ai-composer.md`, `docs/mcp/README.md`, `docs/cli/README.md`, `docs/architecture/threat-register.json`
- [x] T003 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: privacy_summary.cpp:72; src/qt/consent.cpp:44; src/mcp/protocol/server.cpp) `src/ai/consent/privacy_summary.cpp`, `src/qt/consent.cpp` and the introduction of both servers

## Phase 2: Closing

- [x] T004 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: context_scope.h:15, excluded_bars.h:9, bar_diff_request.h:9 name private_gate) Search for each use of `context_scope`, `excluded_bars` and `bar_diff_request`; they stay for the open item MG-3941, and each header says that private marks are held by `private_gate`
- [x] T005 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: no. 6421 and the docs and policy tests of the product scope Passed; the governance tests run in CI only, no governance or docs test failed in windows-ci run 52648030020 at a14ae37733 by C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f) Run this test and the docs, policy and governance tests; name the logs here
- [ ] T006 Apply the PF, run, name log and line here
- [x] T007 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: converge.md is there) Converge: FR and SC with file and line or test

**Dependencies**: MG-4341 first.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-004, SC-001, SC-002, SC-003 | T001, T002, T006 | `private.docs` |
| FR-002 | T003 | `private.docs` |
| FR-003 | T001, T004 | `private.docs` |
