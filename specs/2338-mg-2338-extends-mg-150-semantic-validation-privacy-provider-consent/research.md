# Research: MG-2338

## R1 Model entry paths (audit, to confirm in implementation)
| Path | Where model MGL becomes a score | Validation today |
|---|---|---|
| MCP authoring tools (model tool calls) | src/mcp/tools/authoring_tools.cpp:128 `mgl::compile` | yes (compile -> validateSemantics, compiler.cpp:554) |
| MGL patches / transactions (tool loop staging) | src/mgl/transaction.cpp:48 | yes (validateSemantics on the plan) |
| Role task receipts | request_journal.cpp:179 takes a compiled RevisionEnvelope; checks envelope and locks | depends on the caller compiling MGL first: lead composer / specialists (src/orchestration/specialists/lead_composer.cpp calls validateSemantics) |
| Studio MGL commands used by agents | src/cli/studio/studio_mgl.cpp | to confirm (includes semantic.h) |
Decision: test each row with a planted invalid MGL change from a mock model; add a single guard where a row is "no".
Alternative: validate inside recordReceipt (rejected: receipts carry scores, not MGL; it would duplicate compile).

## R2 Tests the register may cite
`governance.threat_model` accepts explicit `add_test(NAME ...)` names and QtTest stems `tests/unit/test_*.cpp`
(threat_model.cpp header). Decision: T01 cites `backlog.r8_065.ac01` and `test_mgl_transaction`; T20 "Transactional MGL
patches" cites `test_mgl_patch` and `test_mgl_transaction`; "MGL robustness fuzzing" cites `test_mgl_robustness` and
`cli.r6_mgl_fuzz_modes` (tests/cli/CMakeLists.txt:1382).

## R3 Planted faults
- V1 compile path skips validateSemantics -> ac01 fails (MG-150 reverted).
- V2 transaction stages without validation -> ac01 fails.
- V3 the register cites an unregistered test -> `governance.threat_model` fails.
- V4 the guide still says "Open threats: T01 ... T20" while the register says implemented -> guide-facts or threat-model check fails (confirm which check reads the guide in implementation).
