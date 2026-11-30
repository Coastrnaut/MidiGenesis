# Tasks: MG-298 Cloud integration regression

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/smoke-evidence.md, quickstart.md
**Tests**: required (constitution V, test-first). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Create fixture directory `tests/fixtures/cloud_regression/` with the smoke manifest `smoke_manifest.json` (MG-128 two records `arms: "*"`, declared real, required; MG-181 record `arms: "*"`, declared real, required false; synthetic mock and negative fixtures) (FR-014)
- [X] T002 [P] Write synthetic fixtures in `tests/fixtures/cloud_regression/`: `mock_local.json` (declared mock, fake server harness), `mock_labelled_real.json` (smoke_kind real, response model containing "mock"), `claude_on_loopback_labelled_real.json` (Claude provider on 127.0.0.1, declared real), `no_usage_labelled_real.json` (real-looking, `usage_reported` false), `real_remote_shape.json` (complete real remote shape, fake ids not containing markers, declared mock to exercise the under-claim warning) (FR-012, FR-013)

## Phase 2: Foundational (tests first)

- [X] T003 Declare the contract in `include/midigenesis/ai/smoke_evidence.h` (types and functions from contracts/smoke-evidence.md, no bodies yet) (FR-012)
- [X] T004 Write `tests/core_standalone/cloud_regression_check.cpp`: classifier unit cases (revision "40 lowercase hex", timestamp `YYYY-MM-DDTHH:MM:SSZ`, status `completed`, â‰¥1 ok send with usage and response model, remote request id, endpoint/mode/provider consistency, every mock marker), declared-kind verdicts, manifest run over the repository reader; register `core.cloud_regression` in `tests/CMakeLists.txt` with PASS_REGULAR_EXPRESSION `cloud_regression_check: OK` and `MG_REPO_DIR` (FR-012..FR-014)
- [X] T005 Write `tests/qt/test_cloud_regression.cpp` with one slot per scope area (credentials, consent, tls, redirects, tool injection, cancellation, rate limits, budget accounting, audit/redaction, local provider, mock evidence classified mock) over `MockHttpServer` (FR-001..FR-010)
- [X] T006 Build with stub-less header to capture the red phase (link errors / failures) in `.autonomy/evidence/MG-298/red-phase.log`

## Phase 3: User Story 2 - Mock and real smoke distinguished (P1) MVP

- [X] T007 [US2] Implement arm discovery, field lookup (arm then top level; at most 64 arms per record) and `classifySmokeArm` in `src/ai/smoke_evidence.cpp` (FR-012)
- [X] T008 [US2] Implement `checkDeclaredKind` (`smoke.mock_labelled_real`, `smoke.invalid_labelled_real`, `smoke.under_claimed`, `smoke.label_conflict`) in `src/ai/smoke_evidence.cpp` (FR-013)
- [X] T009 [US2] Implement `parseSmokeManifest`, `runSmokeManifest` (bounded 4 MiB per record, `absent` for optional missing files, `missing` for required) and report text in `src/ai/smoke_evidence.cpp` (FR-014)
- [X] T010 [US2] Run `core.cloud_regression` in Release and core-only Debug; MG-128 records classify real (local) (SC-003)

## Phase 4: User Story 1 - Regression suite over the stack (P1)

- [X] T011 [US1] Credentials and failover slots: no credential sends nothing; 401â†’403â†’ok fails over with notices naming accounts and no key text; ledger attribution per account (FR-002) in `tests/qt/test_cloud_regression.cpp`
- [X] T012 [US1] Usage-limit slots: 429 with retry-after, spend-limit 429, 529 never switch automatically; limit notice; manual selection applies to the next request (FR-003)
- [X] T013 [US1] Consent slots: no grant and revocation send nothing; grant sends (FR-004)
- [X] T014 [US1] TLS/policy slot: plain HTTP to public/private hosts, non-allowlisted HTTPS, user-info and offline refused before connecting; `providerTlsConfiguration()` VerifyPeer + TLS 1.2+ (FR-005)
- [X] T015 [US1] Redirect slot: 307 with Location to another host â†’ `net.redirect`, one request only (FR-006)
- [X] T016 [US1] Tool-injection slot: unoffered tool refused with no handler run; injected tool-result text leaves tools/model/max tokens unchanged on the next request (FR-007)
- [X] T017 [US1] Cancellation slot: silent server, cancel after 200 ms, returns cancelled < 2 s, the attempt is recorded as sent without reported usage and charged at its worst case (32 output tokens), cost unknown (FR-008, SC-004)
- [X] T018 [US1] Budget slot: totals equal reported usage, unknown price labelled unknown, worst-case cap refused before sending without an approver (FR-009)
- [X] T019 [US1] Audit/privacy slot: audit records carry identity, mock flag false for the HTTP adapter, failure codes; fake key never appears in audit JSON, notices or ledger summary (FR-010)
- [X] T020 [US1] Local provider slot: compatible adapter on loopback needs no consent, `remote=false`; fallback to a remote-capable provider refused (US1 AS12)
- [X] T021 [US1] MCP refusal step in `tests/core_standalone/cloud_regression_check.cpp`: unknown tool and edit without grant refused, no candidate created (FR-011)
- [X] T022 [US1] Mock evidence slot: write the suite's evidence record into the build tree and assert it classifies mock and is refused when labelled real (FR-012, FR-013)

## Phase 5: User Story 3 - Historical gates preserved (P2)

- [X] T023 [US3] Run the existing provider tests (`core.provider_ops`, `core.key_accounts`, `core.mcp_standalone`, `test_key_file`, `test_consent`, `test_budget_http`, `test_claude_messages`) unchanged; confirm `git status` shows no change under `.autonomy/evidence/MG-128` (FR-015, SC-005)

## Phase 6: Polish

- [X] T024 [P] Add the MG-298 feature notes to `docs/research/round2-musical-intelligence.md`; map MG-298 to S066, S069, S071, S076, S078, S083, S084 in `docs/research/sources.json` and `docs/research/source-register.md`; run `python -I scripts/research_check.py`
- [X] T025 Save Debug/Release/core build and ctest logs under `.autonomy/evidence/MG-298/`; /W4 /WX clean

## Dependencies

T001â€“T002 â†’ T003 â†’ T004â€“T005 â†’ T006 â†’ US2 (T007â€“T010) â†’ US1 (T011â€“T022; T021 independent of Qt) â†’ US3 â†’ Polish.

## Parallel examples

T002 with T003; T021 (core) with T011â€“T020 (Qt); T024 with any implementation task.

## Implementation strategy

MVP = US2 (the acceptance: classifier + manifest over the real evidence). Then the stack regression (US1), then the
historical-gate run and docs.

## Phase 7: Convergence

- [X] T026 Add a stack case in tests/qt/test_cloud_regression.cpp where the model sends schema-invalid tool input: answered with is_error, handler not run, loop stops after maxInvalidInputs per FR-007 (partial)
- [X] T027 Add a cancel-before-send case in tests/qt/test_cloud_regression.cpp: cancelled, zero requests reach the fake server, active account unchanged per Spec Edge Cases (partial)
