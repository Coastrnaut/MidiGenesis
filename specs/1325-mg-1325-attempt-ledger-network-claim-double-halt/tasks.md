# Tasks: Attempt ledger network claim and double-halt rule (MG-1325)

**Input**: specs/1325-mg-1325-attempt-ledger-network-claim-double-halt/ (spec, plan, data-model, contracts/cli.md)

## Phase 1: Setup

- [x] T001 Register `backlog.cap_0039.ac01_back_no_network_claim_egress_capture` and `backlog.cap_0039.ac02_rerun_provider_halt_same_cell` (cmake -P over mg_evidence, LABELS evidence, TIMEOUT 300, PASS_REGULAR_EXPRESSION) in tests/evidence/CMakeLists.txt

## Phase 2: Foundational

- [x] T002 Add `network` and `captureSha256` to `ledger::Event` in tools/evidence/attempt_ledger.h; `line()` writes them after `utc` only when `network` is set (old lines byte-identical); extend the event initialisers in tools/evidence/lane_switch.cpp

## Phase 3: User Story 1 - a no-network claim says how it is known (P1)

- [x] T003 [US1] In tools/evidence/attempt_ledger.cpp: `--network none` and `--egress-capture FILE` options; read the capture ("whole-number transport_attempts, network_objects, host_lookups", schema mg.evidence.egress_capture/1), refuse malformed (7 evidence.attempt_ledger.capture) or any counter > 0 (7 evidence.attempt_ledger.egress_observed); label observed_none + SHA-256 (64 lowercase hex) or declared_none; `--network` other than none, or a capture without the claim, is usage 2
- [x] T004 [US1] Reader: optional `network` must be observed_none (with a 64-hex capture_sha256) or declared_none, else damaged
- [x] T005 [US1] Write tests/evidence/g005/network_claim.cmake: the 5 scenarios of US1 and the capture and damaged-line edge cases on planted files

## Phase 4: User Story 2 - a provider halt gets exactly one rerun (P1)

- [x] T006 [US2] In `checkAppend` refuse any attempt above the second halted one of a cell with spend_refusal at two different attempts (7 evidence.attempt_ledger.double_halt); `list` adds JSON `double_halts` and `double halt: <cell>` text lines
- [x] T007 [US2] Write tests/evidence/g005/double_halt.cmake: the 5 scenarios of US2 and the rate-limit edge case

## Phase 5: Polish

- [x] T008 Check the interface index (0 defects; it does not list this tool, so nothing was regenerated); build `mg_evidence` and run the quickstart regex

## Dependencies

T002 before T003/T004/T006. US1 and US2 independent after T002.
