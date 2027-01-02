# Implementation Plan: Four checks that a clean-up unregistered run again (MG-4267)

**Branch**: `feat/done-main-0102` | **Date**: 2027-01-02 | **Spec**: [spec.md](spec.md)

## Summary

Nothing is built here. The registrations stand on main under the features they belong to; this plan lists
them, and names the two runs that stay unregistered.

## Technical Context

CTest registrations of existing C++ checks. No new file, option, stored data or contract, so there is no research.md,
data-model.md or contracts folder. No risk area: only registrations are judged here, not what MG-3154 promises about songs.

## Constitution Check

V (honest verification): a check without a subject on main is named, not counted as a pass. Pass.

## The five checks (FR-001 to FR-003)

| Feature | Test in the gate | Real subject or planted cases | Planted fault | Registered in |
|---|---|---|---|---|
| MG-1391 | `governance.daw_checklist_record` | real record summary and guide | `planted(...)` in `tests/core_standalone/daw_checklist_record_check.cpp` | `tests/daw/CMakeLists.txt` |
| MG-2738 | `backlog.mg_2738.sc001_real_records_covered`, `backlog.mg_2738.ac01_negative_needs_a_reason` | real records; planted records | the second test | `tests/repo_check/batches/mg-2738.cmake` |
| MG-3446 | `backlog.cap_0517.ac01_add_checker_research_ledger` | planted only | `selfTestRegisters`, `tools/repo_check/checks/research_registers.cpp` | `tests/repo_check/batches/mg-2149.cmake` (MG-2149) |
| MG-3447 | the same test | planted only | `selfTestProposals`, `tools/repo_check/checks/research_proposals.cpp` | the same |
| MG-3154 (fifth) | `backlog.mg_3154.ac01_second_run_keeps_songs`, `backlog.mg_3154.ac01_runner_keeps_first_songs` | real runs in a scratch folder | none | `tests/governance/CMakeLists.txt`, `tests/evidence/CMakeLists.txt` |

The one test for MG-3446 and MG-3447 runs the self-test of every part of `research-records`
(`tools/repo_check/checks/research_records.cpp`, `selfTest`), so a fault in either part turns it red. Its name and the
comment in `mg-2149.cmake` mention only the ledger part.

The commit ids in the ledger note of MG-4267 (2026-12-25) are not on main. So this plan cites no commits: the proof is the
registrations and tests that stand on main.

## Not registered, with the reason (FR-004)

| Was | Reason | Run by hand |
|---|---|---|
| `governance.research_registers` (MG-3446) | the literature records left main on 2026-12-12 | `mg_repo_check research-records --part registers --root <research checkout>`, MG-3446 amendment 001 |
| `governance.research_proposals` (MG-3447) | the review files left main on 2026-12-12 | `mg_repo_check research-records --part proposals --root <research checkout>`, MG-3447 amendment 001 |

Gate 43 (run 20270102T033636Z at e684946632, `.autonomy/evidence/MG-1807/20270102T033636Z/test-product.log`): tests 3766,
4027, 4028, 4029, 5243 and 5333 passed.

## Project Structure

`specs/4267-mg-4267-four-checks-registered-again/`: spec.md, plan.md, quickstart.md, tasks.md, checklists/. No source file changes.
