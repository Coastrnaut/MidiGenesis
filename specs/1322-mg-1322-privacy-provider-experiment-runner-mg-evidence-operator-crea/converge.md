# Converge: MG-1322 (feat/r7-g011-privacy at e5534f35f9)

Checked by reading the code and against the runs of 23 December 2026 (plan.md Results). C = tools/evidence/kit/run/campaign.cpp,
R = tools/evidence/kit/run/run.cpp, T = tests/evidence/campaign/campaign.cmake (backlog.cap_0036.ac01..ac03).

| Item | Where it is met | Proof | Gap |
|------|-----------------|-------|-----|
| FR-001 | R:343, R:366 (a finished cell is skipped unless it is eligible to rerun) | ac01: cell 1 started once | none |
| FR-002 | R:227 eligibility, R:371 attempt 2 and rerun_of, R:441 `-a2-` name | ac01: cell 2 attempt 2 ok, rerun_of = its interrupted line | none |
| FR-003 | R:163 (before plan.json, artifacts/ or work/ is written) | ac01: paid gives exit 7 rerun_not_allowed, no folder | none |
| FR-004 | R:227 (no attempt 2 twice; a kept output is not rerun); C:175 | ac01: late kill not rerun; a cell interrupted twice not run a third time | none |
| FR-005 | C report fields (planned, with_one_result, with_none, with_more, replayed, cells, reasons) | ac02: pass with planned 6, one result 6 | none |
| FR-006 | C:169, C:172 | ac03: replayed and extra_output name all 6 cells | none |
| FR-007 | C reads only; no process or socket code | ac03: every file is byte-identical after the check | none |
| FR-008 | R:161 (needs --resume), R:227 (modes offline_development, mock, replay only) | ac01: the option alone exits 2 | none |
| FR-009 | C:53-85 exit 3, C:222 exit 7, usage exit 2 | ac02: budget-edited plan exits 3 | none |
| SC-001 | | ac01: 6 outputs, 6 index rows, cell 1 started once | none |
| SC-002 | | ac01: mock calls equal those of an uninterrupted run | none |
| SC-003 | C:167-192 | ac02 (attempts, calls, output size, no result) and ac03 (restart) | none |
| SC-004 | old route unchanged without the option | ac01: 5 outputs without it; 56 evidence.r8_kit* pass unchanged | none |

Outcome: converged. tasks.md is unchanged.
