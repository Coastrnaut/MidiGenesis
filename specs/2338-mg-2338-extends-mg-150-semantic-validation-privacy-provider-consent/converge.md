# Outside converge: MG-2338
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: converged
Skill result: converged

Note: tasks.md boxes T001..T008 are all `[ ]`, but the test, register, generated threat model and guide changes are on
fc642405e1 and the tests passed in gate 2; boxes were not ticked (outside reader).

Validation points: mgl::compile → src/mgl/compiler.cpp:751-753 (validateSemantics, refuse on error);
mgl::applyTransaction → src/mgl/transaction.cpp:47-54 validatePlan (`mgl.tx.invalid_plan`, errors only).
Product entry paths (research.md R1 table) and their route:
- MCP `mgl.compile_candidate` (registered src/mcp/tools/authoring_tools.cpp:251 → :220 → compileSong :173 / compileSession :108) → compile.
- MCP `edit.preview`/`edit.apply` and session-editing tools → src/mcp/workspace.cpp:308 createCandidate → :323 applyTransaction.
- MCP `workspace.create_song`/`workspace.revise_song` → src/mcp/workspace.cpp:574-600 (applyTransaction, compile).
- Role changes → src/orchestration/state.cpp stage (compile, applyTransaction), reached from the composer session.
- Autonomous loop → `studio auto` src/cli/studio/studio_auto.cpp:99 orch::AutonomyLoop → autonomy_loop.cpp realise (lint, compile).

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | all five paths above → compiler.cpp:751 or transaction.cpp:48 | yes | backlog.r8_065.ac01 (tier_gate): compileToSong, compileToSessionAndPatch, createAndReviseSong, roleChanges, autonomousLoop (model_mgl_validation_check.cpp:139-232) | Passed | diagnostics, e.g. "the edited plan is not valid: [code] message" transaction.cpp:50 | ac01 (refused with diagnostic code) | — |
| FR-002 | same | yes | backlog.r8_065.ac01 (branch heads unchanged per path) | Passed | — | — | — |
| FR-003 | valid control on each path becomes a candidate/proposal | yes | backlog.r8_065.ac01 | Passed | — | — | — |
| FR-004 | docs/architecture/threat-register.json T01 mitigation text and status implemented, test backlog.r8_065.ac01 | n/a (process: register) | governance.threat_model (tier_fast,tier_gate) | Passed | register text | governance.threat_model | — |
| FR-005 | register T20: test_mgl_transaction, test_mgl_patch, test_mgl_robustness, cli.r6_mgl_fuzz_modes (all tier_gate, Passed) | n/a (process: register) | governance.threat_model; governance.threat_model_negative (tier_fast,tier_gate) | Passed | — | — | — |
| FR-006 | generated threat model current | n/a (process) | governance.threat_model | Passed | — | — | — |
| FR-007 | docs/guides/privacy-security.md:691,695,705 | n/a (process: docs) | docs.guide_privacy_security (tier_fast,tier_gate) | Passed | "T01 and T20 were open until MG-2338 ..." | docs.guide_privacy_security | — |
| FR-008 | planted reversion (test design): ac01 checks behaviour on every path, so removing validation from one path fails it | n/a (process) | backlog.r8_065.ac01 | Passed | — | — | — |
| FR-009 | mock providers only in ac01 | n/a (test property) | backlog.r8_065.ac01 | Passed | — | — | — |
| FR-010 | stored songs opened and replayed unchanged | yes | backlog.r8_065.ac01 warningsAndStoredSongs (:282) | Passed | — | — | — |
| FR-011 | transaction.cpp:49-52 refuses only Severity::Error; compiler sem.ok() | yes | backlog.r8_065.ac01 (warning travels with the candidate, :286-291) | Passed | candidate `warnings` count | ac01 | — |
| SC-001 | as FR-001/FR-002 | yes | backlog.r8_065.ac01 | Passed | — | — | — |
| SC-002 | register: 0 planned mitigations for T01/T20 | n/a (process) | governance.threat_model | Passed | — | — | — |
| SC-003 | as FR-008 | n/a (process) | backlog.r8_065.ac01 | Passed | — | — | — |

## Gaps
None.
