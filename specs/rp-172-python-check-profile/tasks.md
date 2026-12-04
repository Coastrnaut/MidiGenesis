# Tasks: RP-172 Python check profile

**Input**: Design documents from `specs/rp-172-python-check-profile/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/doc-sections.md, quickstart.md
**Tests**: not requested; validation is re-running the tools (quickstart.md).

## Phase 1: Setup

- [X] T001 Create scratch folder out/eng-support/rp172/ and confirm it is gitignored (`git check-ignore`)
- [X] T002 Read RP-166 docs/lab/eng-support/gate-time-profile.md and the CTest definitions in tests/CMakeLists.txt, tests/round3_guides.cmake, tests/round3_ux.cmake, tests/round5_handoff.cmake; list the 21 checks of FR-001 in docs/lab/eng-support/tools/rp172_run.py `CHECKS`

## Phase 2: Foundational

- [X] T003 Write the in-process tracer docs/lab/eng-support/tools/rp172_trace.py (cProfile + audit hook counting open, subprocess.Popen by kind, os.scandir/os.listdir, glob; unittest modules run serially)
- [X] T004 Write the runner docs/lab/eng-support/tools/rp172_run.py (exact CTest command lines, BELOW_NORMAL_PRIORITY_CLASS, at most 2 jobs, plain.json)
- [X] T005 [P] Write the tree probe docs/lab/eng-support/tools/rp172_hygiene_probe.py (entries and rglob time per top-level dir; tracked files and bytes; worktree and shared checkout, read-only)
- [X] T006 [P] Write the summariser docs/lab/eng-support/tools/rp172_report.py (top cumulative functions, counts; out/eng-support/rp172/summary.txt)

## Phase 3: User Story 1 - Know why each slow check is slow (P1)

**Independent test**: every one of the 21 checks has a time (or skip reason) and a root cause citing a measured number.

- [X] T007 [US1] Run `rp172_run.py --mode both --jobs 2`; output out/eng-support/rp172/plain.json and <name>.prof/.trace.json
- [X] T008 [US1] Run `rp172_hygiene_probe.py` after T007 (keeps at most 2 heavy processes); output out/eng-support/rp172/tree_probe.json
- [X] T009 [US1] Run `rp172_report.py`; read summary.txt and the checker sources (scripts/threat_check.py, scripts/arch_check.py, scripts/guide_facts_check.py, scripts/quality_gate.py, tests/cmake/repo_hygiene_test.cmake, tests/scripts/test_*.py) to name one root cause per check
- [X] T010 [US1] Write the summary table and per-cause findings in docs/lab/eng-support/python-check-profile.md (sections 1-3 of contracts/doc-sections.md)

## Phase 4: User Story 2 - Know why governance.owner_scripts fails in CI (P2)

**Independent test**: 2-3 run ids, one short evidence line each, a cause class, and whether it persists after 483cd629.

- [X] T011 [P] [US2] `gh run list --workflow windows-ci --status failure` and `gh run view <id> --log-failed` into out/eng-support/rp172/ci/; grep governance.owner_scripts
- [X] T012 [US2] Classify the cause (ps51-vs-7 | timeout | environment | other), check ancestry of 483cd629 in failing and passing heads, write section 4 of docs/lab/eng-support/python-check-profile.md

## Phase 5: User Story 3 - Get a concrete fix per check (P3)

**Independent test**: every row has fix (script and function), saving = MG-638 s - projected s, ceiling = projected x 1.5 (at least 5 s), verdict condition.

- [X] T013 [US3] Write sections 5-6 (fixes, acceptance tests, total saving and wall effect) in docs/lab/eng-support/python-check-profile.md

## Phase 6: Polish

- [X] T014 Write section 7 (limitations) and check every number names a source file; word count of the main body under 3000
- [X] T015 Write specs/rp-172-python-check-profile/status.md; confirm `git status` shows only the allowed outputs changed

## Dependencies

T001-T002 → T003-T006 → T007 → T008 → T009 → T010 → T013 → T014 → T015. T011-T012 (US2) are independent of US1 and can run during T007.

## Parallel examples

- T005 and T006 (different files). T011 while T007 runs (network read vs local CPU).

## Implementation strategy

MVP is US1 (diagnosis table). US2 and US3 add the CI cause and the backlog fixes.
