# Tasks: Operator payload report of surplus personal data in cloud requests (MG-1328)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/payload-report.md

**Test regex (targeted run)**: `^(backlog\.cap_0042\.ac01_measure_unneeded_personal_data_cloud|cli\.cap_0042_payload_report|core\.text_fold|governance\.(interface_index|r6_test_honesty))$`

Agent-doable part only: planted songs and planted plain audit files; no provider is contacted and no live model call is
made. Running the report on real session audits is operator-run.

## Phase 1: Setup

- [ ] T001 Write RESUME.md (stage, open tasks) in specs/1328-mg-1328-privacy-provider-privacy-verification-report-operator-operat/RESUME.md

## Phase 2: Foundational

- [ ] T002 [P] Add include/midigenesis/core/text_fold.h and src/core/text_fold.cpp: `foldCaseUtf8` (Unicode simple case folding, one code point to one code point, U+0000..U+058F only, no normalization; invalid UTF-8 bytes kept unchanged), `containsFolded` (substring) and `containsWholeWordFolded` (boundary = start/end or a code point that is not a letter or digit); contract comments name MG-1328 and MG-1298 (shared)
- [ ] T003 [P] Add tests/core_standalone/text_fold_check.cpp (`core.text_fold`): ASCII, Latin-1 (Å/å, Ö/ö), Latin Extended, Greek (Σ/σ/ς fold to σ), Cyrillic (Д/д), Armenian, a CJK string unchanged, precomposed vs decomposed not equal, invalid UTF-8 kept; register in tests/core/CMakeLists.txt (PASS_REGULAR_EXPRESSION "text_fold_check: OK", TIMEOUT 120)
- [ ] T004 Add include/midigenesis/ai/payload_personal_report.h with `PersonalField` (kind title|track_name|metadata|personal_term|account_email|user_name, position, value in memory only, measured, notMeasuredReason short|alias), `OperatorContext` (account_email, user_name "each optional, <= 320 bytes, valid UTF-8, no control characters"; personal_terms "at most 64, each <= 320 bytes"), `PersonalInventory`, `RecordMeasurement` (status cloud|not_cloud|mock|not_measurable), `PayloadReport` (schema `mg.privacy.payload_report/1`) and the four functions of contracts/payload-report.md

## Phase 3: User Story 1 - measure surplus personal fields (P1)

**Independent test**: `backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud`

- [ ] T005 [US1] `personalInventory` in src/ai/consent/payload_personal_report.cpp: title, each non-empty track name (left out when `effectiveTrackAliases(songTrackAliases(c))` leaves it out: alias, role name; reason `alias`), each metadata value in key order, `policy.personalTerms`, context e-mail and user name; values under 3 code points not measured (reason `short`); needed = title with shareTitle, track names with shareTrackNames, never otherwise
- [ ] T006 [US1] `measureRecord`/`measureAudit` in src/ai/consent/payload_personal_report.cpp: status from `AuditRecord.providerClass` (cloud measured; local/offline → not_cloud; mock/replay → mock; cloud without `transcript` → not_measurable); search `transcript->request` with `containsWholeWordFolded` after skipping the placeholders `[personal]`, `[email]`, `[path]`, `[secret]`; outcome `minimal` only when cloud >= 1, not_measurable = 0 and surplus_fields = 0; `not_minimal` when surplus_fields > 0; otherwise `minimal_for_measured`
- [ ] T007 [US1] `payloadReportToJson` in src/ai/consent/payload_personal_report.cpp per contracts/payload-report.md; no value, request text, key or path is written
- [ ] T008 [US1] Planted fixture builders in tests/core_standalone/payload_personal_report_check.cpp: a song with a private title, tracks "Ångström Lead", "Bass", "Kestrel Pad" and "Bs", metadata composer/notes values; a SessionAudit with a clean cloud record, a cloud record carrying "KESTREL PAD" (surplus track_name position 2), a cloud record without transcript, a mock record, a local record and a title-shared case
- [ ] T009 [US1] Cases in tests/core_standalone/payload_personal_report_check.cpp: scenarios 1-5 of User Story 1 and the edge cases (alias/role names, short names, empty names, non-ASCII case, placeholders, no cloud record → `minimal_for_measured`, not-measurable record); SC-003 search of the JSON for every planted value finds none; SC-005 a generated audit of 10,000 cloud records with 20 fields is measured in under 5 s

## Phase 4: User Story 2 - the plant is caught (P1)

**Independent test**: `backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud` (plant part)

- [ ] T010 [US2] In tests/core_standalone/payload_personal_report_check.cpp, a planted measuring function that skips track_name fields; on the one-surplus record it returns minimal; the check asserts the plant's verdict differs from the ground truth (1 surplus) and prints "plant detected"; the check fails if it does not differ

## Phase 5: CLI and polish

- [ ] T011 Add src/cli/studio/studio_privacy_report.cpp: read row `privacy payload-report` (side effect read, base revision none, exit codes {0, 1, 2, 3, 4, 7}) with params `audit` (1..4096, required), `shared` (unique array of "title" | "track_names"), `context_file` (1..4096; keys account_email, user_name, personal_terms); loads the song and `readAuditFile` (src/cli/studio/studio_audit_file.h); context file errors → `privacy.report.context` (2) printing nothing from it; declare `addPrivacyReportCommands` in src/cli/studio/studio_core.h and call it in src/cli/studio/studio_commands.cpp after `addAuditCommands`
- [ ] T012 Add tests/cli/privacy_payload_report_cli_check.cpp (`cli.cap_0042_payload_report`) driving `midigenesis_studio_core` on tests/fixtures/privacy/payload_report/song.mgproj and audit-plain.json (planted, mock/replay providers named, cloud class set by hand, no real data): outcome `not_minimal`, surplus 1, song and audit byte-identical after the run, a bad context file refused with `privacy.report.context`; register in tests/cli/CMakeLists.txt
- [ ] T013 Register `backlog.cap_0042.ac01_measure_unneeded_personal_data_cloud` (program `payload_personal_report_check`, PASS_REGULAR_EXPRESSION "payload_personal_report_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; add rows for the tests the core filter drops to tests/governance/gate_core_step/core-step-dropped-tests.tsv (sorted); add honesty entries for the new driver programs in tests/r6/end_user_paths/honesty-reasons.json
- [ ] T014 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new command and schema literal `mg.privacy.payload_report/1`; document the command in docs/cli/README.md (operator-run on real audits)
- [ ] T015 Build the needed targets, run the test regex above, fill a Results note in specs/1328-mg-1328-privacy-provider-privacy-verification-report-operator-operat/plan.md, delete RESUME.md

## Dependencies

T002 → T003; T002, T004 → T005 → T006 → T007 → T008 → T009 → T010; T007 → T011 → T012; T013..T015 last.
Parallel: T002 and T004 (different files); T003 after T002. US2 depends on US1's fixtures (same file).

## Strategy

MVP is US1 plus US2 (AC-1 with its plant) in the core check; the CLI row (T011, T012) gives the operator the report.
No GUI split: this is an operator artifact, not the send-preview screen.
