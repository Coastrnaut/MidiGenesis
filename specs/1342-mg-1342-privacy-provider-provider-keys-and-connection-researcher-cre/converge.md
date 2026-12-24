# Converge MG-1342
Date: 2026-12-24 · Commit: fc642405e1 · Batch: batch-05 (outside converge, decision 446, dialogue A, A3; 5b)
Outcome: gaps
Reader: outside converge reader, batch 05

Entry point (H): the spec's named harness, the song experiment runner `real_validation fullsong --accept-on-check yes|no`
(tests/tools/real_validation.cpp; option list :9822, parse :4864, refusals :4878-4880, rule :5937-5943, result.json
:6242, checkpoint settings :5279) -> runFullSongWorkflow src/orchestration/full_song_workflow.cpp:612 (variant check :618)
-> tool arm stopAfterTool wrapper :799-809 -> text from the check :811-814 -> one checkDraft :832 -> records
src/orchestration/fullsong_records.cpp:96, :458-459. This runner lives under tests/tools; the spec scopes the feature to
it (Assumptions), and no studio, studio CLI or MCP command sets acceptedDraftOf. Reported to the caller, not counted as a gap.

| ID | Entry-point caller (file:line chain) | Gate test (labels, result) | User-facing promise text (checked by) | Gap |
|----|----|----|----|----|
| FR-001 | H: default false real_validation.cpp:4800; empty acceptedDraftOf leaves loop unchanged full_song_workflow.cpp:800 | backlog.cap_0056.ac02_accept_on_check_harness_takes_the_ch (tier_gate) Passed; backlog.cap_0056.ac02_accept_on_check_cli (tier_gate) Passed | none | - |
| FR-002 | H: stopAfterTool returns true on the first accepted draft full_song_workflow.cpp:801-808 | both ac02 tests Passed (2 sends, not 3) | none | - |
| FR-003 | H: rule returns call.input["draft"] real_validation.cpp:5942; lr.text = draft full_song_workflow.cpp:812 | ac02_harness Passed (unusual spacing kept); ac02_cli Passed (bytes file starts "  {" ends "} \n") | none | - |
| FR-004 | H: checkDraft(text) once full_song_workflow.cpp:832; disagreement not merged | ac02_harness Passed (validationCalls 1, planted disagreement not merged); ac02_cli Passed (validation_calls 1) | none | - |
| FR-005 | H: answer_source "check", from_check fullsong_records.cpp:458-459 | ac02_harness Passed; ac02_cli Passed (from_check 2) | none | - |
| FR-006 | H: no accepted check -> fromCheck -1, final text full_song_workflow.cpp:815-816 | ac02_harness Passed ("never" case) | none | - |
| FR-007 | H: result.json accept_on_check only when on real_validation.cpp:6242; usage refusals :4878-4880; core refusal full_song_workflow.cpp:618 | ac02_cli Passed (plan_only, no rich tools, "maybe", comparison, CLI backend: rc 2, 0 sends, no folder) | "--accept-on-check yes needs --variant tool_use --rich-tools yes and no --comparison yes", "...needs the API backend..." (rc checked, text not checked) | - |
| FR-008 | scripted mocks only in both tests; ac02_cli unsets key variables tests/qt/CMakeLists.txt:587 | ac02_cli Passed (spyZero) | none | - |
| FR-009 | no arm D code added (no planner route found under src/ for this id) | n/a (absence) | none | - |
| SC-001 | as FR-002/FR-003 | both ac02 tests Passed | none | - |
| SC-002 | H: off run keeps today's path | ac02_cli Passed, but it checks only answer_source "provider", no from_check, no accept_on_check; no byte comparison with today's records | none | partial: "identical" not checked byte for byte |
| SC-003 | as FR-004 | both ac02 tests Passed | none | - |
| SC-004 | as FR-008 | ac02_cli Passed | none | - |

Also registered and passed: core.full_song_standalone (tier_gate), governance.interface_index (generated-staleness,tier_fast,tier_gate).

## Gaps
1. SC-002 (partial, test): the off-run records are not compared byte for byte with today's (tasks T007 asked for it);
   backlog.cap_0056.ac02_accept_on_check_cli checks selected fields only. Convergence task T011.
