---
description: "Tasks for MG-2535 part 1: archive-open report"
---

# Tasks: Archive-open report separates lost music from unavailable transcripts (MG-2535 part 1)

**Input**: spec.md, plan.md, data-model.md, contracts/archive-open-report.md, research.md, quickstart.md
**Tests**: requested by the acceptance (backlog.r8_262.ac01, backlog.r8_262.ac03).

## Phase 1: Setup

- [X] T001 Write the resume note specs/2535-mg-2535-extends-mg-490-audit-persistence-privacy-provider-consent-or/RESUME.md (done, next step, commands)

## Phase 2: Foundational

- [X] T002 Declare `ArchiveTranscriptPolicy` (excluded | carried), `ArchiveOpenReport` (exchanges; musicLost, transcriptsExcluded, transcriptsProtected, transcriptsNeverRecorded, noCandidateOrApproval as seq lists; candidateNoApproval count; policy), `archiveTranscriptPolicy(const BackupManifest&)`, `buildArchiveOpenReport(StoreReader&, ArchiveTranscriptPolicy, TranscriptCipher* = nullptr)`, `archiveOpenReportLines`, `archiveOpenReportJson` in include/midigenesis/workspace/archive_open_report.h ("Each seq belongs to at most one transcript list. No text, hash, key or path is held.")
- [X] T003 Implement them in src/workspace/archive_open_report.cpp: lost music = resultHash set and `blobs().contains` false; transcript reason per data-model.md; "At most 20 sequence numbers per line, then `and K more`"; line texts and order exactly as data-model.md; JSON as the contract

## Phase 3: User Story 1 - lost music apart from unavailable transcripts (P1)

**Independent test**: backlog.r8_262.ac01 passes; the planted combined formatter fails its separation check.

- [X] T004 [US1] Write tests/core_standalone/archive_open_report_check.cpp mode `ac01`: in-memory workspace with audited mock exchanges (one linked to a stored result and revision, one linked to a candidate-free result whose blob is then deleted, one refused and unlinked, one with a test-only transcript); report under policy excluded, carried with no cipher, carried with the test cipher; asserts each line and JSON field, "none" when empty, the 20-number cap, and a planted combined one-line formatter rejected by the separation check
- [X] T005 [US1] In src/cli_ws/ws_cli.cpp `cmdRestore`, after the restore, open the new song read-only, build the report with `archiveTranscriptPolicy(report.manifest)` and print the three lines after the existing ones; add `"archive_open_report"` to the JSON; on a store error print `archive-open report: not available (<code>)` with the exit code unchanged
- [X] T005a [US1] Add mode `cli` to tests/core_standalone/archive_open_report_check.cpp that checks the exact restore lines through the same `archiveOpenReportLines` the command prints, and `archiveTranscriptPolicy` from a planted BackupManifest (default exclusions -> excluded, none -> carried)
- [X] T006 [US1] Register `backlog.r8_262.ac01` in tests/privacy_provider.cmake (PASS_REGULAR_EXPRESSION "archive_open_report_check: OK", TIMEOUT 300)

## Phase 4: User Story 2 - no candidate or approval followed (P2)

- [X] T007 [US2] In the `ac01` mode of tests/core_standalone/archive_open_report_check.cpp assert the refused exchange is listed under "no candidate or approval followed" by its seq and the linked one is not

## Phase 5: User Story 3 - linkage to the accepted revision without private text (P2)

- [X] T008 [US3] Add mode `ac03` to tests/core_standalone/archive_open_report_check.cpp: commit a revision, link the audit row with its score blob and revision through ProviderAuditLog::link, read the accepted revision back and assert its score hash equals the row's resultHash, the row names the revision and the MG-485 attempt; planted prompt text, a planted key `sk-ant-api03-PLANTED` and a planted absolute path never appear in any row field or in the report lines or JSON
- [X] T009 [US3] Register `backlog.r8_262.ac03` in tests/privacy_provider.cmake

## Phase 6: User Story 4 - named existing proofs (P3)

- [X] T010 [US4] Run docs.audit_fields, docs.audit_fields_selftest, core.transcript_vault_standalone, test_transcript_dpapi and test_transcript_controls and record the results in the plan's proof table

## Phase 7: Polish

- [X] T011 Add rows for the new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; regenerate and check the interface index if a new JSON field counts as an interface; run governance.interface_index and governance.r6_test_honesty
- [X] T012 Build mg_core_tests and midigenesis_ws through the token, run `^backlog\.r8_262\.` and the cli_ws suite, confirm no golden changed, delete RESUME.md

## Dependencies

T002 -> T003 -> (T004, T005, T007, T008) -> (T006, T009) -> T010 -> T011 -> T012. US2 and US3 extend the US1 test file, so
they run after T004.

## Parallel opportunities

T005 (CLI) and T004/T008 (test file) touch different files and can be written in parallel after T003.

## Implementation strategy

MVP is US1 (T002-T006); US2 and US3 add assertions; US4 only runs existing tests.
