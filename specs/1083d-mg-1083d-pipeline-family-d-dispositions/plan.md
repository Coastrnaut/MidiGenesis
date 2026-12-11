# Implementation Plan: MG-1083d family D slice D (pipeline and process helpers) dispositions

**Branch**: `round8/mg-1083bcd-famd` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Retire `tests/r6/process/planted.py` (no caller; its function lives in `tests/r6/process/planted.cmake` since MG-840)
with a recorded caller proof, drop its temporary allowance in the no-Python-tooling check, and hand the eight pipeline
fixture analyses to MG-1085 in the census. No test registration and no fixture byte changes.

## Technical Context

**Language/Version**: C++20 (one list literal in `tools/repo_check/checks/no_python_tooling.cpp`), TSV data files
**Primary Dependencies**: mg_repo_check (python-census, no-python-tooling)
**Storage**: tracked TSV files under `tests/governance/r8/`
**Testing**: CTest through the test token: governance.r8_python_census(_selftest), governance.no_python_tooling(*),
`^(governance|docs)\.`, evidence.r7_release, evidence.r7_reproduce*, evidence.r7_cleanroom, evidence.r7_run_all
**Target Platform**: Windows x64 slot build (agent-ninja-release)
**Project Type**: repository governance data plus one tool list
**Constraints**: no registration/deviation/frozen/gated/pinned file; no live scripts/experiments Python; no holdout path

## Constitution Check

- Qt-free core: untouched (only tools/repo_check and test data). PASS
- C++/CMake tooling rule: removes Python, adds none. PASS
- Evidence: caller proof and targeted logs under `evidence/`. PASS
- Frozen records/registration: untouched. PASS

## Project Structure

```text
specs/1083d-mg-1083d-pipeline-family-d-dispositions/
  spec.md plan.md research.md data-model.md quickstart.md tasks.md
  evidence/caller-proof.txt evidence/targeted.txt
tools/repo_check/checks/no_python_tooling.cpp     # drop "tests/r6/process/planted.py" from the MG-869c list
tests/r6/process/planted.py                        # deleted
tests/governance/r8/python_census.tsv              # planted.py row removed; 8 fixture rows pending MG-1085
tests/governance/r8/family_d.tsv                   # 9 rows removed
tests/governance/r8/family_d_slices.tsv            # MG-1083d row removed, completion comment
tests/governance/r8/mg965_reconciliation.tsv       # consumers set to the tree value if the census reports drift
```

## Phase 0 / Phase 1

See research.md (decisions), data-model.md (rows), quickstart.md (checks). No contracts: no external interface changes.
Post-design constitution check: unchanged, PASS.
