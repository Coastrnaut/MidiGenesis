# Tasks: The texts say loopback sends are exempt and audits are kept (MG-4598)

**Tests**: required (FR-005, SC-001..SC-003), written first and seen red. Boxes ticked by hand from the implementer's own logs.

## Phase 1: Setup

- [ ] T001 Read tests/core_standalone/shell_header_check.cpp and how it builds a header input with a local provider; read the six guide lines named in spec.md §Facts at the branch's commit and note any line moves

## Phase 3: User Story 1 - The texts match what happens to a local model (P1)

- [ ] T002 [US1] Guide wording check (new case in tests/core_standalone/shell_header_check.cpp or a sibling file registered beside it; it reads the guides from the source folder passed by CMake as a definition, as other core_standalone checks of repository files do, or T001 notes another way): the strings "each destination and model asks for consent first" are absent from docs/guides/engines.md; see it red (FR-002, SC-001)
- [ ] T003 [US1] Change docs/guides/engines.md:193 and :586 to the Clarifications engines.md sentence (FR-002)
- [ ] T004 [US1] AFTER THE OWNER'S YES ONLY: header case in tests/core_standalone/shell_header_check.cpp: with a local provider listed, the tooltip ends with the approved sentence, and `ConsentPolicy{}.loopback == LoopbackConsent::Exempt`; see it red (FR-001, FR-005)
- [ ] T005 [US1] AFTER THE OWNER'S YES ONLY: change src/shell/project_header.cpp:286 to the approved sentence; rebase on MG-4597 if it merged first (same function)

## Phase 4: User Story 2 - The pages say the studio keeps an audit row (P1)

- [ ] T006 [US2] Extend the T002 check: "Not switched on yet" is absent from docs/guides/ai-composer.md's "Workspace audit (MG-490)" section and from both audit sections of docs/guides/privacy-security.md; ai-composer.md:1322 still holds "does not save these audits yet" (FR-003, FR-006, SC-002); see it red
- [ ] T007 [US2] Change docs/guides/ai-composer.md:1329, docs/guides/privacy-security.md:408 and :671 to the Clarifications audit sentence, and start the sentence after each with "this audit row" (spec Clarifications), keeping the rest of each paragraph (FR-003)

## Phase 5: Polish

- [ ] T008 AFTER THE OWNER'S YES ONLY (the plant needs the approved sentence that T004 pins): plant C:/GIT/MidiGenesis-tmp/spec-handover/planted-4598-header-asks-first.patch (tooltip says every send asks first): the T004 case turns red and no other test (SC-003); keep the CTest log beside it
- [ ] T012 Before the owner's answer: add to the T002 check a case that fails unless `ConsentPolicy{}.loopback == LoopbackConsent::Exempt` (the default half of FR-005, which needs no owner text), and run two plants with their CTest logs: planted-4598-loopback-require.patch (the default set to Require; the T012 case red, and T004 too once it exists), planted-4598-old-page-wording.patch (one engines.md "asks for consent first" line and one "Not switched on yet" line put back; the T002 and T006 cases red); never in the repository
- [ ] T009 Confirm by reading that no file of MG-1171..1183 and no docs build file is touched (B10.5)
- [ ] T010 Run `ctest --preset agent-ninja-release -R "shell_header" -j 8` and the product guards (tests/ changed) through the test token; tick from that log only
- [ ] T011 Converge table (FR/SC to file:line and test) for the outside converge; FR-001 stays open until the owner's yes

## Dependencies

US1 guide part (T002-T003), US2 (T006-T007) and T012 can ship before the owner's answer; T004, T005 and T008 wait for it.

## Parallel examples

T003 and T007 touch different files.

## Implementation strategy

Commit 1: guide lines and their checks. Commit 2 (after the owner's yes): header sentence and its test.
