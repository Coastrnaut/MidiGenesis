# Tasks: Per-role rejection rate and pass^k report (MG-1274)

**Input**: spec.md, plan.md, data-model.md, contracts/role-passk.md
**Tests**: required (AC-1 and AC-2 name them); expected values are hand-computed before the code.

## Phase 1: Fixtures and tests first

- [ ] T001 [US1] Write `tests/evidence/role_passk/fixtures/three-roles.jsonl` (bass: (b1,1) 3/3 and (b2,2) 2/3, 4 proposals and 1 rejected per record; drums: (d1,7) 3 of 4 and an excluded (d2,8) with 2 repeats, 2 proposals per record, 4 rejected in all; critic: (c1,1) 3/3 with 0 proposals) and the hand-computed `expected-k3.json` (bass 0.25 / pass_k 0.5 / pass_at_k 1.0; drums 0.333333 / 0.25 / 1.0, tasks 1, tasks_excluded 1; critic null / 1.0 / 1.0)
- [ ] T002 [US1] Write the planted wrong reports `planted-pooled.json` (one pooled pass_k 0.5625 copied to every role) and `planted-any-of-k.json` (pass@k in pass_k) in the same folder
- [ ] T003 [US1] Write `tests/evidence/role_passk/check.cmake`: run `mg_evidence role-passk --records three-roles.jsonl --k 3 --out`, require exit 0, byte-equal to expected-k3.json, not equal to either planted file, `"provider_calls": 0` present; plus an empty-file case giving `"roles": []`; prints `r8_role_passk: OK`
- [ ] T004 [P] [US2] Write refusal fixtures (`bad-schema.jsonl`, `extra-key.jsonl`, `duplicate.jsonl`, `negative.jsonl`, `over-rejected.jsonl`) and `tests/evidence/role_passk/refusals.cmake` (each exit 7 with its code and line, no report file; missing --records and `--k 0` exit 2; missing file exit 3); prints `r8_role_passk_refusals: OK`
- [ ] T005 Register `evidence.r8_role_passk` and `evidence.r8_role_passk_refusals` (LABELS evidence) in `tests/evidence/CMakeLists.txt`

## Phase 2: Command

- [ ] T006 [US1] Implement `tools/evidence/role_passk.cpp` per contracts/role-passk.md (record rule: "rejected (integer, 0 <= rejected <= proposals)", extra or missing keys invalid, blank lines skipped; estimator C(c,k)/C(n,k); pass@k 1 - C(n-c,k)/C(n,k); 6-decimal rounding, halves away from zero; roles in byte order)
- [ ] T007 Register the command: declaration in `tools/evidence/commands.h`, entry in `tools/evidence/commands.cpp`, source in `tools/evidence/CMakeLists.txt`

## Phase 3: Verify

- [ ] T008 Check QUIET, build through the build token, run `^evidence\.r8_role_passk` through the test pool; save the log to `specs/1274-.../evidence/green.txt`

## Dependencies

T001-T005 before T006-T007; T008 last. US2 (T004) is parallel with T001-T003.
MVP: US1 (T001-T003, T005-T008).
