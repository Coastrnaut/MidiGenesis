# Converge: MG-1322 (outside reader)

Date: 2026-12-24. Commit: 8d6b3e0d23. Batch: groups-1378-g8. Outcome: **gaps** (3).

Entry point (product CLI `mg_evidence`): tools/evidence/cli.cpp:117 `builtinCommands()` -> tools/evidence/commands.cpp:48
`kitCommands()` -> tools/evidence/kit/kit_commands.cpp:256 `kit::runCommands()` -> tools/evidence/kit/run/report.cpp:168
-> `kit run` (tools/evidence/kit/run/run.cpp:139) and `kit campaign-check` (tools/evidence/kit/run/campaign.cpp:41).
R = run.cpp, C = campaign.cpp. Tests: ac01/ac02/ac03 = backlog.cap_0036.ac01_resume_without_replay /
.ac02_campaign_caps / .ac03_planted_full_restart (labels evidence;tier_gate, all Passed in join-r1-product.log);
seeds = evidence.campaign_seeds, prepare = evidence.campaign_rerun_prepare (labels evidence;full;tier_gate: not in the gate).

| Item | Caller (product path) | Registered gate test | Promise text checked | Gap |
|------|-----------------------|----------------------|----------------------|-----|
| FR-001 | kit run R:344, R:373 skip finished cells; check C:171 | ac01, ac02 (Passed) | - | none |
| FR-002 | R:160, R:227-252 rerun list, R:376-381 attempt 2 / rerun_of | ac01 (Passed); same-seed proof only in seeds (full) | - | partial: same seed/brief of the rerun proven only by seeds, not in the gate |
| FR-003 | R:162-163 refuse7 rerun_not_allowed before writes | ac01 (Passed; campaign.cmake:236 checks code) | code `evidence.kit.rerun_not_allowed` checked | none |
| FR-004 | R:227-257 | ac01, ac02 (Passed) | - | none |
| FR-005 | C:159-193 | ac02 (Passed) | "campaign pass: N cells, one result each" (C:213) not checked by any test | low: text unchecked |
| FR-006 | C:170-180 | ac03, ac02 (Passed) | - | none |
| FR-007 | C reads only | ac03 (Passed, files unchanged) | - | none |
| FR-008 | R:161 usage, R:228 modes, R:448 `-a2-` name | ac01 (Passed) | "--rerun-interrupted needs --resume" (R:161) exit 2 checked by rc | none |
| FR-009 | C:20, C:53-85, C:223 | ac02 (Passed) | - | none |
| FR-010 | R:347-361 failed prepare recorded, removed from rerun list | only prepare (full; not in the gate) | - | **gap: not in the gate** |
| SC-001 | kit run --resume | ac01 (count of outputs); byte identity with an uninterrupted run only in seeds (full) | - | **gap: byte identity not in the gate** |
| SC-002 | kit run | ac01 (campaign.cmake:196, Passed) | - | none |
| SC-003 | kit campaign-check | ac02, ac03 (Passed) | - | none |
| SC-004 | kit run --resume without option | ac01 (Passed) | - | none |

Gaps: FR-010 and SC-001 (byte identity) proven only by tests labelled `full`; FR-002 partial for the same reason; FR-005
text unchecked (low). Money/privacy: none (rerun refused in paid/local_model modes and that refusal is in the gate).
