# Outside converge: MG-4425
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (18)
Skill result: tasks_appended (Phase 8, T016..T016)
This replaces the author's earlier converge.md (with its list of 28 plants); that one stays in Git history.

Read only, no build or run. This is repository tooling, not a product binary: its entry point is the documented command
`cmake -DACTION=builds [-DDELETE=ON] -P cmake/agent_slot.cmake` (cmake/agent_slot.cmake:11-12, :179-181 → mg_idle_builds in cmake/idle_builds.cmake),
named in docs/guides/build.md:413-425. It has no CLI/MCP/studio caller and needs none; it is counted as reached through that command.
Tests: governance.r6_agent_slot_builds (tests/governance/CMakeLists.txt:442-451 → tests/r6/agent_slot/slot_builds_test.cmake) and governance.build_token
(the token record) are registered with labels `full,tier_fast,tier_gate`. Both are on the MG_GATE_FULL_GOVERNANCE list (tests/gate_scope.cmake:55-59), so
the gate excluded them: **neither is in the gate-2 results**. They run only in CI (phase 1). Every row that needs a test is therefore "not in the gate".

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | agent_slot.cmake:179-181 → idle_builds.cmake:502-590 (one line per tree, "would go"/"kept", GB) | yes (tooling command) | governance.r6_agent_slot_builds (full,tier_fast,tier_gate) | not in the gate | "would go  <tree> ... GB  branch X is merged into main, last used ... ago" (:493, :569) | slot_builds_test.cmake (CI only) | not in the gate |
| FR-002 | dry run: removal only under `if(DELETE)` (:548, :570) | yes | as FR-001 (fingerprint before/after) | not in the gate | - | - | not in the gate |
| FR-003 | DELETE=ON: rechecks (:468-500) then removal (:433, :459), sum line | yes | as FR-001 | not in the gate | last line: trees and GB removed | CI only | not in the gate |
| FR-004 | merged + moved + 2 h, or idle 3 days; MERGED_HOURS / IDLE_HOURS (:3, :468-500) | yes | as FR-001 | not in the gate | "not used for ..." | CI only | not in the gate |
| FR-005 | no branch → idle only (:468-500) | yes | as FR-001 | not in the gate | - | - | not in the gate |
| FR-006 | changed/unknown files, MERGE_HEAD/CHERRY_PICK_HEAD/REVERT_HEAD/rebase (:238-250) | yes | as FR-001 | not in the gate | line names the first file or the merge | CI only | not in the gate |
| FR-007 | _builds_running (:385-415, :543-545) | yes | as FR-001 | not in the gate | "a program in it is running: X" | CI only | not in the gate |
| FR-008 | token record `<token>.owner` written by cmake/build_token.cmake; read at idle_builds.cmake:174-190 | yes | governance.build_token, governance.r6_agent_slot_builds (full,tier_fast,tier_gate) | not in the gate | - | - | not in the gate |
| FR-009 | main checkout, own folder, locked, protected names, PROTECT (:60-70, :610) | yes | as FR-001 | not in the gate | - | - | not in the gate |
| FR-010 | "holdout" entries never opened or removed (:66, :298, :354-355, :420) | yes | as FR-001 | not in the gate | line gives the number kept and that the folder stays | CI only | not in the gate |
| FR-011 | IS_SYMLINK checks, links removed as links (:298, :360, :433, :528) | yes | as FR-001 | not in the gate | - | - | not in the gate |
| FR-012 | "not a build tree of this folder" (:525-529) | yes | as FR-001 | not in the gate | "not a build tree of this folder" | CI only | not in the gate |
| FR-013 | gate.lock refusal with DELETE (:624-627), QUIET always (:621-622) | yes | as FR-001 | not in the gate | "a gate is running; nothing is removed until it has ended" | CI only | not in the gate |
| FR-014 | unknown state kept with its reason, others still handled (:310, :248) | yes | as FR-001 | not in the gate | - | - | not in the gate |
| FR-015 | docs/guides/build.md:413-425 | n/a (process: documentation) | - | - | "cmake -DACTION=builds -DDELETE=ON ... # remove the trees marked \"would go\"" | none | - |
| SC-001 | as FR-003 | yes | as FR-001 | not in the gate | - | - | not in the gate |
| SC-002 | 28 plants (T012), outside the repository | yes | as FR-001 | not in the gate | - | - | not in the gate (plants are process; the cases themselves are CI-only) |
| SC-003 | as FR-003 | yes | as FR-001 | not in the gate | - | - | not in the gate |
| SC-004 | one command (agent_slot.cmake:179) | yes | as FR-001 | not in the gate | - | - | not in the gate |
| SC-005 | as FR-015 | n/a (process: documentation) | - | - | - | - | - |

## Gaps
1-14. FR-001..FR-014: proved only by governance.r6_agent_slot_builds and governance.build_token, both on the gate's `full` exclusion list
(tests/gate_scope.cmake:55-59), so not run by gate 2 at fc642405e1. [lost-work] applies to FR-006, FR-007, FR-008, FR-009, FR-010, FR-012: these are
the rules that keep work and protected folders; a regression would delete work, and the product gate does not check them.
15-18. SC-001..SC-004: same cause.
T013 (registration, gate scope) is unticked; the test is registered, but in the `full` scope, not the product gate. New task T016.

## What shows the success criteria today (2026-12-31)

- SC-001, SC-003, SC-004: `governance.r6_agent_slot_builds` and `governance.build_token` run in CI, not in the gate. Both Passed in linux-ci
  52946003357 at 9106d3ae71 (no. 3519 and 3523).
- SC-002: on 2026-12-23 each of 28 rules was taken out in turn, and the case of that rule failed. The table stands in this file at 7798170490.
  It covers those 28 rules. On 2026-12-25 MG-4730 (5e056702ff) added one more reason to keep a tree, songs in it, with a case of its own; that
  rule belongs to MG-4730. The code of the 28 rules in cmake/idle_builds.cmake is the same as then, and so are the lines of
  cmake/build_token.cmake that write the record (:689-692). The plants were not run again on today's files.
- SC-005: docs/guides/build.md:423-438 (part "Reference", section 6, "Repository checks").
