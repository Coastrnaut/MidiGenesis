# Tasks: MG-1083d family D slice D (pipeline and process helpers) dispositions

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in this folder.
**Tests**: no new tests; the existing census, no-Python-tooling and pipeline evidence tests prove the slice.

## Phase 1: Setup

- [X] T001 Record the fixture analyses' blob hashes before any edit in specs/1083d-mg-1083d-pipeline-family-d-dispositions/evidence/fixture-hashes.txt (`git ls-files -s tests/r6/pipeline/orchestrator/fixtures/analyses`)

## Phase 2: User Story 1 - Retire the dead process helper (P1)

**Independent test**: caller proof shows import 0, command 0; census and no-Python-tooling pass without the file.

- [X] T002 [US1] Write the caller proof (git grep of `process/planted.py`, `import planted`, `from planted`; one `path:line<TAB>kind` line per hit, kinds comment, data-row, allowance, historical, import, command; totals line) in specs/1083d-mg-1083d-pipeline-family-d-dispositions/evidence/caller-proof.txt
- [X] T003 [US1] Delete tests/r6/process/planted.py (only if T002 shows import 0 and command 0)
- [X] T004 [US1] Remove "tests/r6/process/planted.py" from the MG-869c Temporary list in tools/repo_check/checks/no_python_tooling.cpp (the two workspace oracle entries stay)
- [X] T005 [US1] Remove the planted.py rows from tests/governance/r8/python_census.tsv and tests/governance/r8/family_d.tsv

## Phase 3: User Story 2 - Fixture analyses to MG-1085 (P2)

**Independent test**: census lists the 8 files `pending MG-1085`; no family D row; fixture hashes unchanged.

- [X] T006 [US2] Set tests/r6/pipeline/orchestrator/fixtures/analyses/{_common,e81..e87}.py to `pending	MG-1085` with a reason naming the runner in tests/governance/r8/python_census.tsv
- [X] T007 [US2] Remove their 8 rows from tests/governance/r8/family_d.tsv; drop the MG-1083d row from tests/governance/r8/family_d_slices.tsv and add a dated `#` completion comment
- [X] T008 [US2] Run the census (python-census with a --files list); set any drifted consumers in tests/governance/r8/mg965_reconciliation.tsv to the tree value; census OK

## Phase 4: Polish

- [X] T009 Rebuild through the build token (agent-ninja-release) and run the targeted ctest through the test token (`^(governance|docs)\.` and `^evidence\.r7_(release|reproduce|cleanroom|run_all)`), log in specs/1083d-mg-1083d-pipeline-family-d-dispositions/evidence/targeted.txt; recheck fixture hashes equal T001
- [X] T010 Tick tasks, commit and push

## Dependencies

T001 -> T002 -> T003 -> T004/T005; T006..T008 after T005 (same files); T009 after all. US2 does not depend on US1
except through shared TSV files (sequential edits).

## Implementation Strategy

MVP is US1 (the only Python deletion). US2 is a data move. One build and one targeted run cover both.
