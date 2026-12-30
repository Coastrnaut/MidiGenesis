# Tasks: MG-1331 Pin certified only by a matching reply; loopback-bypass proof for the local plan call

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/pin-certification.md
**Tests**: required (the ledger acceptance names planted faults). Parts: A (now), B (after MG-1329), C (now); about 2.5 h.

**CTest regex**:
`^(backlog\.cap_0045\.ac0[12]_.*|core\.r6_pin_model|core\.r6_audit_fields|backlog\.cap_0043\.ac01_apply_key_ring_connect|cli\.studio_critique\.local_qwen|cli\.studio_critique_s5a_loopback|core\.studio_critique_local_qwen)$`
plus the audit export identity test (tests/ai/audit/audit_export_identity_check.cpp; the agent confirms its registered
name with `ctest -N` and adds it). The change touches tests/ and CMake files, so also run
`ctest --preset agent-ninja-product` (cycle-time rule 2c).

**New tests**:
- `backlog.cap_0045.ac01_pin_certified_only_by_matching_reply` -> `mg_core_tests r6_pin_model_check cap0045_ac01` (tests/core/CMakeLists.txt, after core.r6_pin_model; PASS_REGULAR_EXPRESSION "r6_pin_model_check: OK cap0045_ac01")
- `backlog.cap_0045.ac02_local_plan_call_loopback_bypass` -> `mg_qt_tests studio_critique_local_ws_check $<TARGET_FILE:midigenesis_ws> <scratch> bypass` (tests/cli/studio/critique/critique.cmake, inside the same `if(MIDIGENESIS_BUILD_QT ...)` block, same ENVIRONMENT; PASS "studio_critique_local_ws_check: OK bypass")
- Part B extends MG-1329's `backlog.cap_0043.ac01_apply_key_ring_connect` (no new name)

**Planted faults** (each refused; the check prints `planted <id>: refused`):
- P1 certify from the list: a record with `pin_held` true written before any reply (FR-001)
- P2 accept any listed model: a reply naming the other listed model recorded `pin_held` true (FR-002)
- P3 missing id taken as the pin: an ok reply with no model recorded `pin_held` true (FR-002; today's behaviour)
- P4 one stop code for both cases (part B): not-reported stopped as `connect.served_model_mismatch`
- P5 a send after a stop (part B, FR-004)
- L1 loopback bypass: the always-accept rule (a plain TCP connect from the test) reaches the stand-in for at least one form while the host refuses every form with zero connections (FR-008)

## Phase 1: Setup

- [X] T001 Search tests for scripted mocks that reply ok with an empty model under a pin (`git grep -n "pinnedModel\|Pinned" tests` and the mock scripts they load) and list the expected `pin_held` values that part A changes; update only those expectations, in the same commit as T003 (reader tick01, 2026-12-24: commit 4664927897 changes the expectations with T003; core.r6_pin_model, core.r6_audit_fields Passed)

## Phase 2: User Story 1 - The pin is certified only by a reply that names it (P1)

**Independent test**: `ctest -R "^backlog\.cap_0045\.ac01_"`

- [X] T002 [US1] Add mode `cap0045_ac01` to tests/core_standalone/r6_pin_model_check.cpp: a fresh `SessionAudit` with a pinned `ModelSelectionRecord` (pin `model-a`, list `model-a`, `model-b`) and a scripted mock through `RecordingProvider`: before any send 0 records (P1); reply `model-a` -> `pin_held` true; reply `model-b` -> `pin_held` false with `model` "model-b" (P2); ok reply with empty model -> `pin_held` false and `model_reported` false (P3); a failed call keeps today's values; a second fresh audit starts with 0 records; an old audit JSON with `pin_held` true and no `model_reported` reads back unchanged (FR-006) (reader tick01, 2026-12-24: backlog.cap_0045.ac01_pin_certified_only_by_matching_reply Passed)
- [X] T003 [US1] In src/ai/consent/audit.cpp (RecordingProvider::send, `if (pinned)` at about line 357) set `rec.pinHeld = rec.modelReported && req.model == sel.pinnedModel && rec.model == sel.pinnedModel;` and update the MG-657 comment in include/midigenesis/ai/audit.h:119-121 ("false when a pin exists and the requested or served id differs, or the answer named no model") (reader tick01, 2026-12-24: src/ai/consent/audit.cpp:595, include/midigenesis/ai/audit.h:153)
- [X] T012 [US1] `pinStatus(const AuditRecord&)` in include/midigenesis/ai/audit.h and `pin_status` on every pinned call of the audit export (FR-010); the schema row in src/cli/studio/studio_audit.cpp; the words held, not held and not proven in tests/ai/audit/audit_export_identity_check.cpp (reader tick01, 2026-12-24: audit.h:203, audit.cpp:430, :889, studio_audit.cpp:188, audit_export_identity_check.cpp:156-157; backlog.r8_374.ac07 Passed)
- [X] T004 [US1] Register `backlog.cap_0045.ac01_pin_certified_only_by_matching_reply` in tests/core/CMakeLists.txt with an MG-1331 comment naming this spec folder (reader tick01, 2026-12-24: tests/core/CMakeLists.txt:421-423; Passed)

## Phase 3: User Story 1, part B - two stop reasons (after MG-1329)

**Depends on**: MG-1329 T004 and T009 built. If MG-1329 is still unbuilt when this is scheduled, fold T005 into MG-1329 T004 (lead ruling).

- [X] T005 [US1] In MG-1329's stop in src/ai/consent/audit.cpp: an ok reply with empty served id under a pin fails with `connect.served_model_not_reported`; another id keeps `connect.served_model_mismatch`; both set the stop flag so later sends are refused before the provider (P4, P5) (reader tick01, 2026-12-24: audit.cpp:441, audit.h:209; core.r6_pin_model Passed)
- [X] T006 [US1] Extend tests/qt/cap_0043_key_ring_connect_check.cpp with the ring-only, two-listed-models case: a fresh `ConnectFlow` from the planted ring (test key planted at run time, never printed), replies `model-b` then (new flow) empty: the two codes, 0 further adapter sends, no record with `pin_held` true (reader tick01, 2026-12-24: tests/qt/cap_0043_key_ring_connect_check.cpp:172-174; backlog.cap_0043.ac01_apply_key_ring_connect Passed)

## Phase 4: User Story 2 - The local plan call cannot bypass the loopback rule (P2)

**Independent test**: `ctest -R "^backlog\.cap_0045\.ac02_"`

- [X] T007 [US2] Add a third argument `bypass` to tests/cli/studio/critique/critique_local_ws_check.cpp: after the existing fresh-project import and cases (1) no consent exit 8 with zero connections and (4) one POST with `provenance.endpoint` equal to the stand-in origin, run case (7): for each form `localhost.`, `127.1`, `2130706433`, `0.0.0.0`, `[::ffff:127.0.0.1]`, `127.0.0.1.example.test` with the stand-in's port, grant that origin in the scratch consent store and run `critique run --provider local:qwen --endpoint http://<form>:<port>`; expect exit 7 with `studio.provider.not_loopback` (every form parses; a usage refusal, exit 2, would mean the form list is wrong and fails the case) and `server.connections` unchanged (reader tick01, 2026-12-24: critique_local_ws_check.cpp:239-247; backlog.cap_0045.ac02_local_plan_call_loopback_bypass Passed)
- [X] T008 [US2] In the same mode, the L1 sensitivity proof: open a plain `QTcpSocket` to each address form and port (no rule; never to a name, which would be looked up outside this computer) and count the connections the stand-in accepts; require at least 1, else fail with "no bypass form reaches this machine on <platform>"; print `planted L1: refused` when the host refused every form while at least one form was reachable (reader tick01, 2026-12-24: critique_local_ws_check.cpp:259-260, required by the passing backlog.cap_0045.ac02_local_plan_call_loopback_bypass)
- [X] T009 [US2] Register `backlog.cap_0045.ac02_local_plan_call_loopback_bypass` in tests/cli/studio/critique/critique.cmake (Qt block) with an MG-1331 comment (reader tick01, 2026-12-24: critique.cmake:77-79; Passed)

## Phase 5: Polish

- [X] T010 Regenerate the interface index for `pinStatus` and the two codes in audit.h; confirm with `governance.interface_index` in the product guards (reader tick01, 2026-12-24: governance.interface_index Passed)
- [ ] T011 (2026-12-30, from the log: gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log: the 8 tests of the regex Passed, among them backlog.cap_0045.ac01_pin_certified_only_by_matching_reply and backlog.cap_0045.ac02_local_plan_call_loopback_bypass; the log is the run of the product guards) Run the CTest regex and `ctest --preset agent-ninja-product` through the test token; report per test, with part B marked "waits on MG-1329" if it is not built

## Dependencies

T001 -> T002 -> T003 -> T012 -> T004 (US1 part A). T005-T006 after MG-1329. T007-T009 (US2) are independent of US1 and may run
beside it. T010-T011 last.

## Implementation strategy

Part A first (a one-line fix to a real false certification on main), then C, then B once MG-1329 lands.
