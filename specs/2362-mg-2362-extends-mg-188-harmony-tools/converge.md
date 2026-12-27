# Outside converge: MG-2362

- date 2026-12-24
- commit fc642405e1
- batch batch-01
- outcome converged (0 gaps)

MCP chain used below ("M"): stdio MCP server src/cli_ws/mcp_main.cpp:366 `mcp::builtinRegistry()` ->
src/mcp/tool_registry.cpp:430,439 `registerHarmonyTools` -> src/mcp/tools/harmony_tools.cpp:382, `harmony.apply`
registered at :483 -> `apply` :305 -> cadence lambda :332-337 -> `analysis::harmonyCadenceRows`
(src/analysis/harmony_cadence_rows.cpp:71-91) and `harmonyCadenceRowsJson` (:100-123). The same registry also serves the
studio workbench (src/gui/composer_workbench.cpp:697).

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 | M, candidate path harmony_tools.cpp:362-371; rows section, last_bar, planned, ensemble+reason, agrees, notes_changed at harmony_cadence_rows.cpp:110-119 | backlog.r8_089.ac01 (ensembleCadence); tier_gate; Passed | row note "notes unchanged: regenerate to hear the revision"; checked (test :87) | no |
| FR-002 | M; goal = last CADENCE goal harmony_cadence_rows.cpp:73, goal_met :54, JSON :117-118; AT bar :45 | backlog.r8_089.ac02 (previewAgainstGoal); tier_gate; Passed | n/a | no |
| FR-003 | M, preview branch harmony_tools.cpp:338-360 (copy, applyTransaction, lock check, no createCandidate); schema input :489, `candidate_id`/`revision` "present unless preview" :492-493 | backlog.r8_089.ac02 (previewAgainstGoal: candidate count unchanged, no candidate_id/revision, same refusal text as without preview :146-148, locked bar :180-181); tier_gate; Passed | refusal texts compared equal; checked | no |
| FR-004 | M; existing fields and candidate path unchanged harmony_tools.cpp:362-376; new fields optional in the output schema :492-496 | test_mcp_harmony; tier_gate; Passed | n/a | no |
| FR-005 | n/a (descriptive only): rows read only; no metric or registry code touched (harmony_cadence_rows.cpp has no metric calls) | backlog.r8_089.ac01 (cadence_note); tier_gate; Passed | `cadence_note` "...not a quality judgement" (include/midigenesis/analysis/harmony_cadence_rows.h:20); checked (test :91) | no |
| FR-006 | n/a (test-process only): planted projects via tests/support/mcp_workspace_fixture.h | backlog.r8_089.ac01, backlog.r8_089.ac02; tier_gate; Passed | n/a | no |
| SC-001 | as FR-001..FR-003 (MG-188 behaviour has no `cadence` field, so every row assertion fails) | backlog.r8_089.ac01, backlog.r8_089.ac02; tier_gate; Passed | as above | no |
| SC-002 | n/a (regression) | test_mcp_harmony; tier_gate; Passed | n/a | no |

## Gaps

None.

Record note (not a code gap): every task box in tasks.md (T001-T011) is still `[ ]` although the code and tests exist
and pass in the gate; the author never ticked them. Outside converge ticks nothing; the lead decides.
