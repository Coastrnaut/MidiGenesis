# Tasks: MG-2357 Run setup and one-contract provider comparison (extends MG-180)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/audit-compare.md

**Feature test regex**: `^(backlog\.r8_084\.ac01|backlog\.r8_084\.ac01_host|core\.provider_ops|docs\.audit_fields|cli\.r6_audit_export|test_provider_factory|governance\.interface_index)$`

**Planted faults** (research.md R6), each a case inside the check program:
- S1 the setup is not written (MG-180 reverted) -> ac01 fails "setup missing".
- S2 compareAudits ignores budget -> a pair differing only in caps compares comparable -> ac01 fails.
- S3 `contract_changed` not set when a later send carries a different system prompt -> ac01 fails.
- S4 brief text copied into the setup (planted marker string `PLANTED-BRIEF-7f3a`) -> ac01's no-text assertion fails.
- S5 the guide's "Recorded fields" lacks a `kRunSetupFields` entry -> `docs.audit_fields` fails.

Tests are requested (FR-008). Mocks and replays only; no provider call; 0 USD.

## Phase 1: Foundational

- [X] T001 Add `PromptFormatDeclaration {name, version}`, `RunSetup` (fields of data-model.md: prompt_format, system_hash, brief_hash, tools, tool_schema_hash, output_schema_hash | null, budget | null, model_requested, effort | null, temperature | null, max_output_tokens, provider_class, mock, contract_fingerprint, contract_changed), `kRunSetupFields`, `std::optional<RunSetup> runSetup`, `promptFormat`, `declaredBudget` (optional `BudgetLimits`) and `declaredTemperature` to `SessionAudit` in include/midigenesis/ai/audit.h (reader tick02, 2026-12-24: include/midigenesis/ai/audit.h:59, :173-237)
- [X] T002 Implement `contractFingerprint(const RunSetup&)` (sha256 of canonical JSON of {prompt_format, system_hash, brief_hash, tool_schema_hash, output_schema_hash, budget}) in src/ai/consent/audit.cpp (reader tick02, 2026-12-24: src/ai/consent/audit.cpp:165)

## Phase 2: User Story 1 - Every run records its full setup (P1)

- [X] T003 [US1] In `RecordingProvider::send` (src/ai/consent/audit.cpp:282) stamp `runSetup` on the first request handed to the provider (sha256 of system, of the first user turn after redaction, tool hash, output schema hash, model, effort as sent, maxTokens, declared temperature) plus `promptFormat` and `declaredBudget` (null when undeclared; `src/qt/provider_factory.cpp` declares the enforced caps); identity values through `redactTelemetryValue`; set `contract_changed` on a later send whose system, brief, tool or output schema hash differs (reader tick02, 2026-12-24: src/ai/consent/audit.cpp:627-643, src/qt/provider_factory.cpp:488-499)
- [X] T004 [US1] Write `run_setup` in `auditToJson` and read it in `auditFromJson` (absent = setup unknown; format version stays 2; never rewrite an old audit) in src/ai/consent/audit.cpp (reader tick02, 2026-12-24: src/ai/consent/audit.cpp:293, :360-363)
- [X] T005 [US1] Add a `run_setup` row block to "## Recorded fields" in docs/guides/privacy-security.md listing `kRunSetupFields`, and add `{"kRunSetupFields", "include/midigenesis/ai/audit.h"}` to the list table in tools/repo_check/checks/audit_fields.cpp (beside lines 28-30) so S5 is caught (reader tick02, 2026-12-24: docs/guides/privacy-security.md:430, tools/repo_check/checks/audit_fields.cpp:31; docs.audit_fields Passed)

## Phase 3: User Story 2 - Compare only under one contract (P1)

- [X] T006 [US2] Add `AuditComparison compareAudits(const SessionAudit&, const SessionAudit&)` in include/midigenesis/ai/audit.h and src/ai/consent/audit.cpp: comparable only when both setups exist, neither has `contract_changed`, no contract field is unknown and fingerprints match; otherwise reasons name each differing or unknown field (`prompt_format`, `system_hash`, `brief_hash`, `tool_schema_hash`, `output_schema_hash`, `budget`, `setup_unknown`, `contract_changed`); per-run facts per FR-005; `runs` empty when not comparable; `mock` true when either run is mock; no text fields (reader tick02, 2026-12-24: include/midigenesis/ai/audit.h:299, src/ai/consent/audit.cpp:704)
- [X] T007 [US2] Add the `audit compare A B` row and catalog (exit codes 0, 2 studio.usage.audit, 3 studio.io.audit; examples) beside `audit export` in src/cli/studio/studio_audit.cpp `addAuditCommands`; read-only, song optional, sends nothing (reader tick02, 2026-12-24: src/cli/studio/studio_audit.cpp:129-134, :239-258)
- [X] T008 [US2] Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new command (reader tick02, 2026-12-24: interface-index.json:8183; governance.interface_index Passed)

## Phase 4: Tests

- [X] T009 Write tests/core_standalone/run_setup_compare_check.cpp (mock providers wrapped by `RecordingProvider`): US1 fields present, no `PLANTED-BRIEF-7f3a` in the setup, old audit fixture reads with setup unknown and its bytes are unchanged after reading; US2 same contract on two mock providers comparable and labelled mock; one case per contract field changed (SC-002); unknown budget -> not comparable `budget`; S1-S4 cases; prints `run_setup_compare_check: OK` (reader tick02, 2026-12-24: backlog.r8_084.ac01 Passed; plants S1-S4 run inside it at :265-285)
- [X] T010 Register in tests/workspace/CMakeLists.txt beside core.provider_ops: `mg_test_program(mg_core_tests run_setup_compare_check core_standalone/run_setup_compare_check.cpp)`, `add_test(NAME backlog.r8_084.ac01 COMMAND mg_core_tests run_setup_compare_check)`, `PASS_REGULAR_EXPRESSION "run_setup_compare_check: OK"` (reader tick02, 2026-12-24: tests/workspace/CMakeLists.txt:373-374; backlog.r8_084.ac01 Passed)
- [X] T011 Add `backlog.r8_084.ac01_host` in tests/cli/CMakeLists.txt inside the `if(TARGET midigenesis_studio_core)` block next to cli.r6_audit_export: run `studio audit compare` on two recorded mock audits (comparable) and on a caps-differing pair (not comparable, names `budget`); a missing argument exits 2 (reader tick02, 2026-12-24: backlog.r8_084.ac01_host Passed)
- [X] T013 Add `runSetupRecordsTheEnforcedCaps` to tests/qt/test_provider_factory.cpp (FR-012: the caps and the local temperature in the setup are those of the built chain) (reader tick02, 2026-12-24: test_provider_factory Passed)
- [X] T012 Update core.provider_ops expectations (tests/core_standalone/provider_ops_check.cpp) only if it asserts the exact audit-level key set; add a core-step-dropped-tests.tsv row only if the gate core filter drops a new test (reader tick02, 2026-12-24: core.provider_ops Passed; tests/governance/gate_core_step/core-step-dropped-tests.tsv:601-602)

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005; T006 needs T004; T007 needs T006; T008 after T007; T009-T011 after T007; T012 last.
Parallel: T005 with T006.

## Implementation Strategy

MVP is US1 (T001-T005 + the US1 cases of T009/T010). Split proposal if over ~3 h: MG-2357a = US1, MG-2357b = US2 + CLI.
