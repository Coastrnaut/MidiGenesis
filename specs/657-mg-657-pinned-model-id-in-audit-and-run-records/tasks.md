---
description: "Task list for MG-657 (R6-044) pinned model id in audit and run records"
---

# Tasks: Pinned model id in audit and run records (MG-657)

**Input**: Design documents from `specs/657-mg-657-pinned-model-id-in-audit-and-run-records/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/model-selection-record.md, quickstart.md

**Tests**: Required (preamble S5, test-first). One named test, `core.r6_pin_model` (program `r6_pin_model_check`), with one
labelled block per acceptance scenario; each block must fail (compile or CHECK) before the implementation it guards.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 [P] Create mock model list fixtures tests/r6/pin_model/models.json (two Opus models with release dates, one Sonnet, one retired Opus; the pinned target is the older Opus) and tests/r6/pin_model/models_newer.json (the same plus a newer Opus listed first)
- [ ] T002 Register `core.r6_pin_model` in tests/core/CMakeLists.txt (`mg_test_program(mg_core_tests r6_pin_model_check core_standalone/r6_pin_model_check.cpp)`, link mg_core, fixture dir argument, PASS_REGULAR_EXPRESSION `r6_pin_model_check: OK`), never in the top-level tests/CMakeLists.txt; re-run `cmake --preset windows-msvc`

## Phase 2: Foundational (test-first skeleton)

- [ ] T003 Write tests/core_standalone/r6_pin_model_check.cpp skeleton: fixture loader, a mock `ClaudeModelsPort` (isMock true, serves a fixture page), a recording `ClaudeConnectCommitPort` (pinnedModel configurable), a counting scripted mock `ModelProvider` that records every request model, and `CHECK` helpers; prints `r6_pin_model_check: OK` only with 0 failures

## Phase 3: User Story 1 - pinned run uses exactly the pinned model (P1) MVP

**Goal**: every call and every audit record of a pinned run uses the pinned id; a wrong-model call is refused and detectable.
**Independent Test**: blocks US1.1-US1.5 of `core.r6_pin_model`.

- [ ] T004 [US1] Test block US1.1 in tests/core_standalone/r6_pin_model_check.cpp: pin the older Opus, connect against models.json, assign `ConnectResult.selection` to `SessionAudit.modelSelection`, send 3 calls via `RecordingProvider` with the pinned id; expect selection pinned, 3/3 request models = pin, every record `selection: pinned`, `pinned_model`, `model`, `pin_held: true`, `capability_probe: not_probed`
- [ ] T005 [US1] Test block US1.2: connect again with the same pin against models_newer.json; expect the pinned id selected, no announcement, the newer id named nowhere as selected
- [ ] T006 [US1] Test block US1.3 (negative): pinned audit, send one request with another model id; expect `ok=false`, failure code `connect.pinned_unavailable`, the inner provider received 0 requests for it, record `pin_held: false`, `model` = sent id, `requested_model` = pin
- [ ] T007 [US1] Test block US1.4 (negative): inner provider serves a different model id; expect record `model` = served id, `requested_model` = pin, `pin_held: false`
- [ ] T008 [US1] Test block US1.5: pin an unlisted id and the retired id; expect `connect.pinned_unavailable`, not connected, no other model chosen
- [ ] T009 [US1] Add `SelectionReason` (`pinned` | `newest` | `best_available` | `none`), `ModelSelectionRecord` (fields "selection, model, pinned_model, reason, announcement, capability_probe"), `selectionReasonName`, `selectionRecordOf`, `ConnectResult::selection` to include/midigenesis/ai/claude_connect.h and src/ai/claude_connect.cpp; fill `ConnectResult::selection` in `ClaudeConnector::commit`
- [ ] T010 [P] [US1] Add `kCapabilityProbeNotProbed` ("not_probed") and `capabilityProbeResult()` to include/midigenesis/ai/model_parameters.h and src/ai/model_parameters.cpp (no probe request is ever sent; capabilities stay declared)
- [ ] T011 [US1] Extend `AuditRecord` (selection default "none", pinnedModel "", pinHeld true, capabilityProbe "not_probed"), `kAuditRecordFields` (+ `selection`, `pinned_model`, `pin_held`, `capability_probe`) and `SessionAudit::modelSelection` in include/midigenesis/ai/audit.h; write/read them in src/ai/audit.cpp (absent on read → defaults, format stays 2)
- [ ] T012 [US1] In `RecordingProvider::send` (src/ai/audit.cpp): stamp each record from `audit_.modelSelection`; for `selection == pinned` refuse a request whose model differs from the pin before calling the inner provider (code `connect.pinned_unavailable`, kind `PolicyRefused`, not retryable, `requested_model` = pin, `pin_held: false`); set `pin_held: false` when the served id differs from the pin
- [ ] T013 [US1] Update the Recorded fields table in docs/guides/privacy-security.md with the four new record fields (keeps `docs.audit_fields` green)

## Phase 4: User Story 2 - unpinned run announces and records `selection: newest` (P1)

**Goal**: announcement before the first call; `selection: newest` in every record.
**Independent Test**: blocks US2.1-US2.3 of `core.r6_pin_model`.

- [ ] T014 [US2] Test block US2.1: no pin, models.json; expect newest Opus selected, `ConnectResult.announcement == "model not pinned; using <newest id>"`, the announcement is `notices[0]`, and the provider received 0 requests at that point
- [ ] T015 [US2] Test block US2.2: send 2 calls; every record `selection: newest`, `pinned_model` "", `model` = newest id, `pin_held: true`, `capability_probe: not_probed`
- [ ] T016 [US2] Test block US2.3: a list with no Opus, `acceptAlternative`; expect `selection: best_available` and the announcement naming that model
- [ ] T017 [US2] Add `unpinnedAnnouncement(id)` and `ConnectResult::announcement` in include/midigenesis/ai/claude_connect.h / src/ai/claude_connect.cpp; set it (and insert it first in `notices`) for `newest` and `best_available` commits only

## Phase 5: User Story 3 - run records carry the model selection (P2)

**Goal**: the six-field run-record fragment round-trips; `none` runs and older audits read correctly.
**Independent Test**: blocks US3.1-US3.3 of `core.r6_pin_model`.

- [ ] T018 [US3] Test block US3.1: `selectionRecordToJson` for pinned and newest has exactly the six keys; `selectionRecordFromJson` round-trips with 0 differences; an unknown `selection` value is refused with `audit.format`; the audit JSON top level has `model_selection`
- [ ] T019 [US3] Test block US3.2: an audit without a selection (scripted mock only); every record `selection: none`, `pinned_model` "", `pin_held: true`, `capability_probe: not_probed`, `mock: true`
- [ ] T020 [US3] Test block US3.3: a format-2 audit JSON without the new fields (record and top level) reads without error as `selection: none`, `pin_held: true`
- [ ] T021 [US3] Add `selectionRecordToJson` / `selectionRecordFromJson` (exactly "selection, model, pinned_model, reason, announcement, capability_probe"; unknown selection → `audit.format`) to include/midigenesis/ai/claude_connect.h and src/ai/claude_connect.cpp; write/read `model_selection` in src/ai/audit.cpp

## Phase 6: Polish and evidence

- [ ] T022 Build windows-msvc-release (below-normal, -j 8); test-count check `ctest --preset windows-msvc-release -N -R "^(core\.r6_pin_model)"` gives Total Tests: 1
- [ ] T023 Run `R6RX='^^(core\.r6_pin_model)'` ctest in windows-msvc-release plus `core\.(claude_connect|provider_ops)|docs\.audit_fields`; core-release build and tests skipped (B6, the gate covers them)
- [ ] T024 Merge main (commit at once), rebuild, run the full Release ctest `-j 8` below-normal; rerun load-related timeouts alone
- [ ] T025 Write evidence under .autonomy/evidence/MG-657/<utc>/ (commands, exit codes, log sha256, revision) and confirm `grep -c "\- \[ \]" checklists/*.md` prints 0 per file
- [ ] T026 Final P9 report to the lead

## Dependencies

- T001-T003 before every story; tests T004-T008 before T009-T013; T014-T016 before T017; T018-T020 before T021.
- US2 and US3 depend on T009/T011 (shared types) but are otherwise independent of US1's refusal logic.
- Phase 6 after all stories.

## Parallel examples

- T001 and T010 touch disjoint files ([P]); everything in claude_connect.* and audit.* is sequential.

## Implementation strategy

MVP = US1 (pinned id held and detectable). Then US2 (announcement), then US3 (fragment and back-compat). One build per phase; commit WIP after each phase.
