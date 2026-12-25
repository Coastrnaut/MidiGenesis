# Outside converge: MG-1348
Date: 2026-12-24. Commit: 8d6b3e0d23 (gate 3's commit). Batch: conv-r batch-00 (outside reader, owner decision 450; decision 446, dialogue A, A1-A3).
Readers: outside reader of conv-r batch-00 (verdicts-00.tsv, outcome-00.tsv); box judge D (judge-D-verdicts.tsv).
Outcome: converged
Skill result: converged
This replaces the outside converge.md of commit b54b1e2211 (outcome there: gaps, 2 low, results read from the group logs); that version stays in Git history. Its two gaps are answered under Gaps below.

Gate: gate 3, run 20261224T145510Z (.autonomy/evidence/MG-1807/20261224T145510Z/test-product.log). Test lines confirmed Passed there:
backlog.cap_0062.ac01_price_role_call_real_limit_dry_run #3470, governance.interface_index #753, governance.r6_studio_cli_reference #3419.

| Req | Entry point and caller chain (file:line) | Gate test (labels) | Verdict | Evidence | Gap |
|-----|-----|-----|-----|-----|-----|
| FR-001 | studio role run --dry-run [--session] -> src/mcp/studio/studio_roles.cpp cmdRoleRun :232/:257 -> worstCaseBlock :192-219 | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | calls = max turns + 1; tokens and cost scaled (roles_check.cpp:460-). | — |
| FR-002 | studio role run --dry-run [--session] -> src/mcp/studio/studio_roles.cpp cmdRoleRun :232/:257 -> worstCaseBlock :192-219 (upper_bound always set) | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | Line in JSON with and without session and in the text answer (roles_check.cpp:473-506). | — |
| FR-003 | studio role run --dry-run [--session] -> src/mcp/studio/studio_roles.cpp cmdRoleRun :232/:257 -> worstCaseBlock :192-219 (--session covered/dimension) | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | Advice only; admission unchanged. | — |
| FR-004 | studio role run --dry-run [--session] -> src/mcp/studio/studio_roles.cpp cmdRoleRun :232/:257 -> worstCaseBlock :192-219 (maxTurns from command) | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | — | — |
| FR-005 | dry run only | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | — | — |
| FR-006 | test | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | Registered under the exact name; it asserts the line, so the planted fault (line removed) fails it (plant run by hand, per tasks). | — |
| SC-001 | as FR-001 | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | 2/3/8 turns -> 3/4/9 calls. | — |
| SC-002 | as FR-002/006 | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | — | — |
| SC-003 | dry run | backlog.cap_0062.ac01_price_role_call_real_limit_dry_run [tier_gate] Passed | met | — | — |
| T005 | studio_roles.cpp:576-579 schema | governance.r6_studio_cli_reference; governance.interface_index Passed | met | Open box; really done? yes: worst_case is in the role run price schema (:576-579) and the generated-reference checks passed. | — |

## Open boxes
- T005 (tasks.md:23): judge D: done (src/mcp/studio/studio_roles.cpp:576 and :579; #753 and #3419 Passed, the index is not stale). Ticked with this record.
- T008 and T009 (tasks.md:40-41) were added by the replaced converge.md after gate 3's commit, so no reader of conv-r judged them. They stay open here and need a verdict before the feature is recorded.

## Gaps
None by the conv-r reader. The replaced record named two low gaps:
- Text output of the upper-bound line unchecked (now T008). The conv-r reader found the text answer checked (FR-002 row, roles_check.cpp:473-506); the case is at tests/cli/studio/roles/roles_check.cpp:499-506 (run without --json, the sentence searched in the output), unchanged since 8d6b3e0d23.
- Interface index not regenerated (now T009). tests/resources/generated/reference/interfaces/interface-index.json holds no worst_case at 8d6b3e0d23; judge D reads governance.interface_index Passed as the index not being stale. Whether the index is meant to list output schemas was not settled by either reader.
