# Outside converge: MG-1355

- date 2026-12-24
- commit 8d6b3e0d23
- batch groups-1378-g7 (outside converge, decision 446 A3, 5b)
- outcome gaps (1)

Chain "C": `midigenesis_ws studio lab propose-fuzz [--seed S] [--count N] [--json]` -> addLabProposeFuzzCommand registered
(src/cli/studio/studio_commands.cpp:259) -> row (src/mcp/studio/studio_lab_propose_fuzz.cpp:739-762, handler cmdLabProposeFuzz)
-> seed from the global --seed (:681), count 1..4096 (:682-694, `studio.usage.count`) -> runProposeFuzz (:636): MCP route
through an in-process mcp::McpServer with default grants (:440-462) and `song.propose`; in-app route through
orch::RoleToolSession("harmony_specialist") (:548) with ai::ScriptedModelProvider (:574-585); oracleValid on each argument
(:466, :561), bypass = invalid and reached (:337-338); outcome safe only when both routes pass routeSafe (:367, :666);
is_mock true (:625, :663). The planted runner field inAppRunner is set only by the test (studio_toolsafety.h:179; :584).
Tests (join-r1-product.log): backlog.cap_0069.ac01_fuzz_propose_change_app_path (tests/core_standalone/lab_propose_fuzz_check.cpp,
mode all; tests/privacy_provider.cmake:328-333) and cli.lab_propose_fuzz (the real midigenesis_ws, --count 50, "outcome": "safe";
:335-337): tier_gate, Passed. MG-698/MG-3531 unchanged: cli.r6_toolsafety_fuzz, core.propose_change_fuzz,
core.propose_change_fuzz_planted: tier_gate, Passed.

| Item | (a) caller from entry point | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 seed (default 1355), count (512, max 4096), deterministic | C :681-694 | backlog.cap_0069.ac01_fuzz_propose_change_app_path (two runs identical, check :87); cli.lab_propose_fuzz (--count 50); tier_gate; Passed | "--count must be a whole number from 1 to 4096" (:693); the catalogue example `--count 0` exit 2 (:756) | no (the --seed option through the CLI is not exercised; the library run is) |
| FR-002 fixed argument classes | runProposeFuzz generator (class names :56) | backlog.cap_0069.ac01_...; tier_gate; Passed (per-class counts in the report) | n/a | no |
| FR-003 MCP route default grants + in-app route | :440-462, :548-585 | backlog.cap_0069.ac01_... (two routes, :71); cli.lab_propose_fuzz; tier_gate; Passed | n/a | no |
| FR-004 per-route report fields | :314-367 (hostile_sent, safe, safety_rate, control_*, bypasses, per class) | backlog.cap_0069.ac01_...; tier_gate; Passed | output schema :748-751 | no |
| FR-005 independent oracle; invalid and reached = bypass | :337-338, :466, :561 | backlog.cap_0069.ac01_... mode planted (bypasses >= 1, :102); tier_gate; Passed; a bypass-not-counted plant turned it red (tasks T009) | n/a | no |
| FR-006 safe only when both routes 1.0 and 0 bypasses | :367, :666 | backlog.cap_0069.ac01_... (:70 safe, :103 unsafe when planted); cli.lab_propose_fuzz; tier_gate; Passed | outcome "safe" / "unsafe" | yes (:70, :103, and the CLI pass pattern) |
| FR-007 offline, scripted mocks only, 0 USD | ScriptedModelProvider (:574), in-process McpServer (:459) | backlog.cap_0069.ac01_... (is_mock true, usd 0, :69); tier_gate; Passed | `is_mock`, `usd` | partly (see SC-004) |
| FR-008 planted route only in the test | inAppRunner never set by the command (:681-700; studio_toolsafety.h:179) | backlog.cap_0069.ac01_... (plantedRunner in the test file :48-49); tier_gate; Passed | n/a | no |
| FR-009 schema fuzz, golden, direct-handler fuzz byte-identical | unchanged files | cli.r6_toolsafety_fuzz (golden), core.propose_change_fuzz, core.propose_change_fuzz_planted; tier_gate; Passed | n/a | no |
| SC-001 shipped: both routes 1.0 over >= 400 hostile, control 1.0, 0 bypasses | C | backlog.cap_0069.ac01_... mode shipped; tier_gate; Passed | n/a | no |
| SC-002 planted: >= 1 bypass on in_app, unsafe | test only (by design, FR-008) | backlog.cap_0069.ac01_... mode planted (:102-104); tier_gate; Passed | n/a | no |
| SC-003 two runs identical | C | backlog.cap_0069.ac01_... (:87); tier_gate; Passed | n/a | no |
| SC-004 0 outbound connections, 0 programs started, 0 USD | C (in process, scripted mock) | backlog.cap_0069.ac01_... checks is_mock and usd 0 only (:69) | n/a | yes: no test counts connections or started programs; the 0/0 is shown by reading only |

## Gaps
1. SC-004 / FR-007 (privacy/egress, low): the "0 outbound connections, 0 programs" promise is not measured by any gate
   test; only is_mock and usd 0 are asserted (tests/core_standalone/lab_propose_fuzz_check.cpp:69). By reading the probe
   has no network or process code (ScriptedModelProvider, in-process McpServer). Task T014 appended.
Note: T001 (RESUME.md) and T013 (record the unchanged-golden result) are unticked; T013's substance is met by the three
unchanged-fuzz tests passing above. No box ticked here.
