# Specification Analysis Report: MG-1373

Run of `/speckit-analyze` on spec.md, plan.md and tasks.md (with research.md, data-model.md and
contracts/reply-receipt.md), 2026-12-22. The findings were fixed in the same commit as this report (column "Fix").

| ID | Category | Severity | Location(s) | Summary | Fix |
|----|----------|----------|-------------|---------|-----|
| C1 | Coverage | MEDIUM | spec.md User Story 1 scenario 3; tasks.md T009 | A joined multi-turn reply that is resolved and adopted has no test case; only the unjoined (held) case and the joined-hash mismatch (S9) are tested | T009 adds a resolved joined reply (planted sender returns two turns) recovered as `replied` with `joined_sha256` checked |
| C2 | Coverage | MEDIUM | spec.md FR-009 (a recovered song counts as finished); tasks.md T009 | No task checks the run's end report after recovery | T009 asserts the second run ends `done` (exit 0) with both cells finished |
| U1 | Underspecification | LOW | spec.md Edge Cases | What `factory rerun --cell N` does for a recovered cell was not stated | Edge Case added: the existing rerun rule applies (a new attempt, sent only on a person's command); this id does not change rerun |
| I1 | Inconsistency | LOW | data-model.md Events vs spec.md FR-003 | data-model names the event kind `recovered`; spec says "one event" without its kind | FR-003 now names the event kind `recovered` |
| I2 | Inconsistency | LOW | tasks.md T006 state of `receipt_unsaved` event | The event carries state `sending`; data-model did not say | data-model Events line gives the state `sending` |

**Coverage Summary**

| Requirement | Has task? | Task IDs | Notes |
|---|---|---|---|
| FR-001 | yes | T003, T006 | receipt fields and privacy |
| FR-002 | yes | T005, T007, T013 | ordered checks |
| FR-003 | yes | T008, T009 | adopted note, one event |
| FR-004 | yes | T012, T013 | refusal reasons S1..S9 |
| FR-005 | yes | T008, T010, T009 (spendSoFar) | |
| FR-006 | yes | T008, T009 (send counts) | no resend or switch |
| FR-007 | yes | T010, T011 (N1) | |
| FR-008 | yes | T009 (planted route) | |
| FR-009 | yes | T008, T009 (C2 fix) | |
| FR-010 | yes | T004, T006, T011 (R1) | |
| SC-001 | yes | T009 | |
| SC-002 | yes | T011 | |
| SC-003 | yes | T013 | |
| SC-004 | yes | T009 | |

**Constitution alignment**: no conflict (Qt-free core; no send, resend or switch; the record is never rewritten by
recovery; spend stays at its bound; the receipt holds no prompt, reply text or credential).

**Unmapped tasks**: none (T001, T002, T014-T018 are setup, guard and polish).

**Metrics**: 10 FR, 4 SC, 18 tasks, coverage 100%, ambiguities 0, duplications 0, critical 0.

**Next actions**: none blocking; the build agent may implement.
