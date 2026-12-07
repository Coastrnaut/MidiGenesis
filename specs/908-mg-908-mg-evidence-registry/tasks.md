# Tasks: `mg_evidence registry`, `selfcheck`, `transcript verify` (MG-908)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/evidence-registry.md, quickstart.md
**Tests**: requested (FR-011): `evidence.r7_registry`, `evidence.r7_selfcheck`, `evidence.r7_transcript`

## Phase 1: Setup

- [X] T001 Add experiments.cpp, registry.cpp, selfcheck.cpp, transcript.cpp, secret.cpp and registry_commands.cpp to tools/evidence/CMakeLists.txt; register the commands in tools/evidence/commands.cpp
- [X] T002 [P] Add docs/cli/schema/evidence-registry.schema.json, evidence-selfcheck.schema.json and evidence-transcript.schema.json (FR-013)
- [X] T003 [P] Write tests/evidence/registry/oracle.py (python -I; check, write, order, reuse, selfcheck, verify, secret as canonical JSON) (research D4)

## Phase 2: Foundational

- [X] T004 Implement the secret-like rule in tools/evidence/secret.h and tools/evidence/secret.cpp. Patterns `sk-ant-`, `sk-[A-Za-z0-9_-]{20,}`, `(?i)\bbearer\s+\S` and `AKIA[A-Z0-9]{16}`. Also refused: a value after an option whose name ends in key, token, password or secret, and a 40+ character mixed-case run that is not a 40/64-character hex digest. Call it from runCli before dispatch in tools/evidence/cli.cpp (FR-008).
- [X] T005 Implement the freeze.py and runner helpers in tools/evidence/experiments.h and tools/evidence/experiments.cpp: read_text_lf, entry_texts, sha256_text, Index rows matched per line, scripts_sha256 with __pycache__ and .pyc skipped (research D1).

## Phase 3: User Story 1 - registry (P1)

- [X] T006 [US1] Implement generate, load_registry (3 unreadable, 5 malformed, unknown dependency, cycle), check, order (Kahn's algorithm, ready set by entry number), current_key and reuse_check in tools/evidence/registry.h and tools/evidence/registry.cpp (FR-001..FR-004)
- [X] T007 [US1] Register `registry check|write|order|reuse-key` in tools/evidence/registry_commands.cpp
- [X] T008 [US1] Write tests/evidence/registry/registry.cmake. Compare against the oracle on the repository, on a copy for `write` (byte-identical) and on each planted edit: missing, duplicate, unknown, arm, cost, stale hash, cycle, unknown dependency, malformed schema. Include the reuse key with and without an evidence-build record. Register `evidence.r7_registry` (SC-001).

## Phase 4: User Story 2 - selfcheck (P1)

- [X] T009 [US2] Implement preflight, postflight, the observer start (`mg_repo_check offline-probe watch --allow-loopback --timeout 120 --`), the violates rule, the Qt PATH child environment and selfcheck.json / selfcheck-probe.json in tools/evidence/selfcheck.cpp (FR-005, FR-006)
- [X] T010 [US2] Write tests/evidence/registry/selfcheck.cmake. Run the planted MG-790 root, its clean run and the eight defects through both the oracle and mg_evidence, and compare the failing check per case. Include the real E35 dev folders arranged as a pipeline run (condition 9). Register `evidence.r7_selfcheck` (SC-002).

## Phase 5: User Story 3 - transcript verify and secrets (P1)

- [X] T011 [US3] Implement op verify (v1 chain: not_json, malformed, not_canonical, record_hash, prev_link, head, schema subset; v0 structure; unchained under --chain/--schema) in tools/evidence/transcript.cpp (FR-007)
- [X] T012 [US3] Write tests/evidence/registry/transcript.cmake. Record a dev session with the MG-737 helpers (`studio.py op studio` against the real studio host), make each tamper copy (at least 14), and compare the outcome, step and reason of `op verify` with `transcript verify`. Cover the secret-like arguments: refused with exit 5, nothing written. Register `evidence.r7_transcript` (SC-003, SC-004).

## Phase 6: Polish

- [X] T013 Write tests/evidence/registry/keys.txt (condition 9 keys) and check them in the three tests (FR-010)
- [X] T014 Run the tooling_portable and test_honesty governance checks; run the three tests through the build token; tick the tasks

## Dependencies

T004 and T005 come before the stories. US1 comes before US2, because preflight uses check. US3 is independent of US1
and US2.

## Parallel examples

T002 and T003 can run beside T004 and T005. T011 can run beside T006.

## Implementation strategy

MVP is US1 (the registry port). Then selfcheck and transcript verify.
