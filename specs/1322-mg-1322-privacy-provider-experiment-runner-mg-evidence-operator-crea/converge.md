# Converge: MG-1322 (fix/g011-reader-faults, code at e9673d8547)

**Correction of 23 December 2026.** The first version of this file (feat/r7-g011-privacy at e5534f35f9) said "none" in the
gap column for every row and "converged". An independent reader showed that this was wrong:

- The acceptance asks for several briefs and seeds; the campaign had one seed (US1, SC-001).
- SC-003 names every cap, but the budget rule C7 had no test: the only budget case stopped earlier, at the plan's hash.
- A rerun cell whose preparation failed was recorded as failed and then started anyway (now FR-010).
- FR-001 covers a cell that finished for its own reason, but the check only looked for a start after an accepted output.

The table below is new. It was filled in before the first build; that build and its
test run followed on the same day (74 of 76 tests pass at 5c415df0ad; the other two need programs outside this build, see plan.md Results), and every row below has passed.

C = tools/evidence/kit/run/campaign.cpp, R = tools/evidence/kit/run/run.cpp, T = tests/evidence/campaign/campaign.cmake with
ac01 = backlog.cap_0036.ac01_resume_without_replay, ac02 = ..ac02_campaign_caps, ac03 = ..ac03_planted_full_restart,
seeds = evidence.campaign_seeds, prepare = evidence.campaign_rerun_prepare.

| Item | Where | Test | Gap |
|------|-------|------|-----|
| FR-001 | R:344, R:373 (a finished cell is skipped); C:94, C:99, C:171 (the check) | ac01 (cell 1 started once); ac02 (start after an own failure) | none |
| FR-002 | R:227 eligible cells, R:378 attempt 2 and rerun_of | ac01; seeds | none |
| FR-003 | R:163 (before anything is written) | ac01 (paid: exit 7, no folder) | none |
| FR-004 | R:227-257 (no second rerun; a kept output is not rerun); C:176 | ac01 (late kill, interrupted twice); ac02 attempts | none |
| FR-005 | C:159-193 rules, report fields after them | ac02 (12 planned, 12 with one result) | none |
| FR-006 | C:170, C:173, C:176-180 | ac03 (all 12 cells named); ac02 | none |
| FR-007 | C reads only; no process or socket code | ac03 (every file unchanged) | none |
| FR-008 | R:161 (needs --resume), R:228 (modes), R:448 (`-a2-` name) | ac01 (the option alone exits 2; output name) | none |
| FR-009 | C:20, C:53-85 exit 3; C:223 exit 7; usage exit 2 | ac02 (edited plan without a new hash exits 3; dry run) | none |
| FR-010 | R:347-361 (second attempt recorded, taken off the rerun list) | prepare (two resumes, one start) | none |
| SC-001 | | ac01 (12 outputs, 12 index rows); seeds (same bytes as an uninterrupted run) | none |
| SC-002 | | ac01 (same mock calls as an uninterrupted run) | none |
| SC-003 | C:159 budget, C:170-180 | ac02 (attempts, calls, output_size, budget with a right hash); ac03 | none |
| SC-004 | old route without the option | ac01 (11 outputs); evidence.r8_kit_ops_cancel | none |

Outcome: converged. Each of the four planted faults turned its test red (plan.md Results). The independent reader answered
YES to this feature on 70f1795ae4; its code has not changed since.
