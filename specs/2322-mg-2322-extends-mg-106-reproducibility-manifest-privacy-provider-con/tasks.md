# Tasks: Declared, assumed and observed model support in the reproducibility record (MG-2322)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/model-support-record.md

**Test regex (targeted run)**: `^(backlog\.r8_049\.ac0[12]|cli\.export|cli\.reproduce|ai\.capability_fingerprint|governance\.(interface_index|r6_test_honesty))$`

## Phase 1: Setup

- [X] T001 Write RESUME.md (stage, open tasks) in specs/2322-mg-2322-extends-mg-106-reproducibility-manifest-privacy-provider-con/RESUME.md (moved out of the repository to C:/GIT/MidiGenesis-tmp/spec6-logs/gate-1-clean/MG-2322/RESUME.md)

Notes from the hand-over note, word for word:

- structured output is observed only on calls without tools whose schema hash differs from the no-schema hash
  (research.md R2 amendment), because the stored schema hash is never empty.
- 2026-12-22 20:10 EST: the written tasks were read against the tree and ticked; open: T013, T014 (build, catalogue regeneration and the targeted run; nothing built or run yet after the merge of main ddf6e82066).

## Phase 2: Foundational

- [X] T002 Declare `kModelSupportSchema = "mg.model_support/1"`, `SupportObservation`, `ModelSupportFact`, `ModelSupportRecord`, `modelSupportRecord(providerName, ProviderKind, modelId, const ProviderCapabilities&, const CapabilityHints&, bool hintsRecorded, const std::vector<SupportObservation>&)`, `observationOf(const AuditRecord&)`, `modelSupportToJson` in new include/midigenesis/ai/model_support.h (Qt-free, no I/O; contract comments citing contracts/model-support-record.md); facts in the fixed order "tool_use | structured_output | system_prompt | streaming | max_output_tokens | context_tokens | reasoning | effort_levels | served_model"

## Phase 3: User Story 1 - declared, assumed and observed support (P1)

**Independent test**: `backlog.r8_049.ac01`

- [X] T003 [US1] Implement the basis rules in new src/ai/provider/model_support.cpp (research R1-R3): declared from set `CapabilityHints` fields (source "model metadata"); assumed from the adapter values (source "provider kind default"; `maxOutputTokens == 0` is unknown); offline provider: every fact `{"value": "none", "basis": "declared", "source": "offline provider"}`; observed only from `completed && !mock` observations for tool_use (tools offered and stop reason tool_use), structured_output (structure requested), served_model (model reported), with `observed_calls` and `expected`; `conflict` when the expected value is false and the fact is observed; `mock_calls` counted, never observed; record holds no prompt, answer, header, host, path, request id, credential or e-mail
- [X] T004 [US1] `observationOf(const AuditRecord&)` in src/ai/provider/model_support.cpp: completed = `responseHash` non-empty and `failureCode` empty; tool call = `stopReason == "tool_use"`; structure = no tools and `schemaHash` differs from the no-schema, no-tools hash (research R2 amendment); reported = `modelReported`; requested id = `requestedModel` else `model`
- [X] T005 [US1] In src/ai/consent/audit.cpp `auditToJson` add `model_support` beside `capability_fingerprints` (one record per provider and model of the audit's records, sorted by provider then model, built from `capabilityHints`, adapter values made from the audit's declared capabilities `toolUse`, `structuredOutput`, `systemPrompt`, `maxOutputTokens` with `kind` from each record's `providerKind` and `streaming` from that kind's adapter default, and its records); `auditFromJson` ignores the member; `capabilityFingerprintsJson` and the fingerprint code untouched; the audit format version unchanged
- [X] T006 [US1] Add `std::optional<Json> support` to `RecordedPlan` in include/midigenesis/export/package.h and write `model["support"]` in `addSeedAndPlanRecords` (src/export/package.cpp) only when it is set; nothing else in the manifest changes
- [X] T007 [US1] In src/workspace/lineage_check.cpp `recordedPlanOf`: when `planOrigin->auditId` is set, read `providerAudit(auditId)` on a read transaction of `service.store()`; if found, take the rows of `providerAuditForSession(row.sessionLabel)` with seq <= auditId, the same provider name and model, build observations (completed = `outcome == AuditOutcome::Completed`; mock = `mock`), the adapter values of the row's `providerKind` (`offline | local-compatible | claude | mock`), no hints (`hints: "not recorded"`), and set `out.support`; a missing row or a read error leaves `support` unset (old route), never an export failure
- [X] T008 [US1] Cases in new tests/core_standalone/model_support_check.cpp (`ac01`): spec US1 scenarios 1-5 on planted capabilities, hints and AuditRecords (real and mock, nothing sent; no provider object is constructed that could send); conflict case; offline provider; two models in one audit sorted; `auditToJson` has `model_support` and the same `capability_fingerprints` bytes as without the change (fingerprint strings compared with fixed expectations); manifest with `RecordedPlan::support` carries `modelRequest.support`; manifest without it equals the pre-feature bytes (stored literal of `reproducibilityManifest` for a fixed song and request, environment fixed); `recordedPlanOf` on an in-memory workspace with planted audit rows fills support, without rows leaves it unset; revert check: the test fails when `support` is not written (MG-106 behaviour); source scan: src/ai/provider/model_support.cpp includes no key ring, keyfile or credential header (FR-009)

## Phase 4: User Story 2 - reproduce answers asserted, two levels named (P1)

**Independent test**: `backlog.r8_049.ac02`

- [X] T009 [US2] New script tests/cli/reproduce_answers.cmake (`cmake_minimum_required(VERSION 3.25)` first line; inputs -DEXE=<midigenesis> -DBUNDLE=<Composition_cli folder> -DWORK=<folder> -DDOCS=<docs/cli/README.md>): copy the bundle into WORK; run `reproduce` and assert `identical:` and exit 0; copy, change `midiSha256` and update that file's hash in the copy's manifest.json, assert `not reproduced: MIDI differs` and exit 5; copy, change a listed file, assert `[bundle.changed]` and exit 4; copy with an `llm:` engine (manifest.json entry updated), assert nondeterministic text and exit 5; missing path, assert exit 3; assert DOCS names both "song" and "binary" levels and `cmake/repro_manifest.cmake`; print "reproduce_answers: OK"
- [X] T010 [US2] Register `backlog.r8_049.ac02` in tests/cli/CMakeLists.txt next to `cli.reproduce` with `FIXTURES_REQUIRED cli_bundle`, PASS_REGULAR_EXPRESSION "reproduce_answers: OK", TIMEOUT 300
- [X] T011 [P] [US2] Reproduce section in docs/cli/README.md: song level (this command, canonical MIDI SHA-256, exit codes 0/3/4/5) and binary level (manual two-clean-builds job of MG-1012/MG-3064, cmake/repro_manifest.cmake, never run by this command, CTest or the gate); the help text in src/cli/main.cpp unchanged

## Phase 5: Polish

- [X] T012 Register `backlog.r8_049.ac01` (model_support_check, PASS_REGULAR_EXPRESSION "model_support_check: OK", TIMEOUT 300) in tests/privacy_provider.cmake; rows in tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops either test (kept sorted); honesty entries in tests/r6/end_user_paths/honesty-reasons.json for the new driver program and script
- [x] T013 Regenerate tests/resources/generated/reference/interfaces/interface-index.json for the schema literal `mg.model_support/1` and check with -DMODE=check ("0 defects") (gate 4c review 2026-12-25: interface-index.json holds mg.model_support/1 (line 6177) and governance.interface_index passed in gate 4c)
- [X] T014 (2026-12-25: gate 4c built and ran the whole regex, run 20261225T034316Z; Results in plan.md) Build the needed targets, run the test regex above, fill plan Results in specs/2322-mg-2322-extends-mg-106-reproducibility-manifest-privacy-provider-con/plan.md

## Dependencies

T002 → T003 → T004 → (T005, T006) → T007 → T008. US2 (T009..T011) is independent of US1. T012..T014 after both.
Parallel: T011 with any US1 task; T005 and T006 touch different files [can overlap].

## Strategy

MVP is US1 (AC-1). US2 delivers AC-2 with no product code change. Split: the studio provider panel and export dialog
display of the support record (src/gui) needs a new id in the studio window slot.

## Phase 6: Convergence

- [X] T015 (2026-12-25, plan.md Results) Fill the plan Results from the gate run of backlog.r8_049.ac01/ac02 and governance.interface_index, per T014 (partial)

## Gate 4c review (2026-12-25)

- T014, T015 (closed later the same day: plan.md now has Results): the build and every regex test (backlog.r8_049.ac01/ac02, cli.export*, cli.reproduce, ai.capability_fingerprint, governance.interface_index, governance.r6_test_honesty) passed in gate 4c, but plan.md has no Results section; only the plan Results fill is missing (the lead can fill it from gate 4c, run 20261225T034316Z).
