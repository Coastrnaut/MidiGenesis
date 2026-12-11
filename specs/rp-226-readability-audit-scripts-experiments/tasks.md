# Tasks: Readability audit of scripts/experiments (RP-226)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md in `specs/rp-226-readability-audit-scripts-experiments/`
**Tests**: none requested; quickstart counts and fixed-string checks are the tests.
**Rules for every task**: read only under `scripts/`, `tools/`, `src/`, `tests/`; no build, binary, token, ctest or
money; no commit (the research lead commits); no Python added to the repository (the scan stays in the session scratch
folder); plain English, regex patterns described in words. F = `docs/lab/research-review-audit/rp-226-scripts-readability.md`.

## Phase 1: Setup

- [X] T001 Run the read-only scan (scratch folder, `python -I`) over every tracked `.py` file under `scripts/experiments/` at the audit commit: lines, functions, regex call lines, functions over 50 lines, functions with 15 or more decision points, risk imports (subprocess, ctypes, importlib, multiprocessing, sibling modules)

## Phase 2: Foundational

- [X] T002 Read the retention rules (`tests/governance/r7/thin_wrappers_retained.txt`, CLAUDE.md Python exceptions, `scripts/experiments/README.md` "Layout after Round 7") and the existing command names (`src/cli/studio_*.cpp`, `tools/evidence/`) and note them for F
- [X] T003 Write F's header and Method section (audit commit, file count, line total, thresholds, finding kinds, the three equivalence test kinds, how "no importer" is checked) in `docs/lab/research-review-audit/rp-226-scripts-readability.md`

## Phase 3: User Story 1 - Per-file findings table (P1)

**Independent test**: quickstart steps 1-4.

- [X] T004 [US1] Write the 53-row table (path, lines, regex sites, long functions, branchy functions, hidden logic, retention rule, change kind) with a total row in F
- [X] T005 [US1] Read every flagged site and write one detail entry per flagged file (line numbers, what the code does in words, proposed change naming the command or "new", equivalence test) in F
- [X] T006 [US1] Check dead-code candidates with fixed-string searches (module name imports and file name on command lines, outside `docs/` and `specs/`) and record the result in F

## Phase 4: User Story 2 - Hand-off to engineering (P2)

**Independent test**: every packet names files, change and equivalence test; order follows spec Clarifications.

- [X] T007 [US2] Write the hand-off note: ordered work packets WP1.. (removal, plain-string rewrite, existing command, new command, waits on a retention rule) with files, change and equivalence test, as the last section of F
- [ ] T008 [US2] Research lead sends the hand-off note to engineering as input to MG-1170 (blocked: research lead commit and message)

## Phase 5: Polish

- [X] T009 Write `specs/rp-226-readability-audit-scripts-experiments/status.md` (files, tasks done and blocked, checklist counts, quickstart results)
- [X] T010 Run quickstart steps 1-6

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 (same file F, in sequence) -> T009, T010. T008 waits on the
research lead.

## Parallel opportunities

None worth splitting: one output file; the scan already covers all files in one pass.

## Implementation strategy

MVP = US1 (the table and details); US2 adds the ordered hand-off in the same file.
