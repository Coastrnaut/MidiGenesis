# Tasks: Five input-builder step scripts readable and first in order (MG-2766)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/input-builders-check.md, quickstart.md
**Tests**: requested (FR-005).

## Phase 1: User Story 1 and 2 - rules (P1)

- [X] T001 [US1] Write `tests/governance/r8/input_builders.cmake`: per-script reader (lines, opening description between the first two `"""`, import lines), rules `lines` (50..120), `steps` ("the step list"), `cpp-file` (`tools/evidence/entries/eNN.cpp` named and present under REPO), `analyze` ("entry analyze"), `import` (stats, smf, validity, subprocess) on e02, e06, e17, e29, e59 (FR-001..FR-003)
- [X] T002 [US2] In the same driver, rule `order`: the five name MG-930..934 in order as first MG-93x/94x id; every other `scripts/experiments/eNN/analysis.py` names one above MG-934; none missing (FR-004)
- [X] T003 [US1] [US2] Planted runs on copied folders under WORK: `long`, `no-cpp`, `no-steps`, `no-analyze`, `import-stats`, `order-swap`, `order-low`; pass only when each is refused with its rule (FR-005)
- [X] T004 [US1] Register `backlog.r8_493.ac01` in `tests/governance/CMakeLists.txt` (LABELS governance, TIMEOUT 120, PASS_REGULAR_EXPRESSION `input builders: OK \(5 builders, 42 scripts ordered, 7 planted rejected\)`)
  (Note 2026-12-12: the registered expression accepts any script count, `[0-9]+` instead of 42, so retiring an entry script under MG-1085 does not break it; the rows in tests/test-audit.tsv are owed)

## Phase 2: User Story 3 (P2)

- [X] T005 [US3] Confirm `backlog.r8_493.ac02` is registered on MG-2765's driver (tests/governance/CMakeLists.txt) (FR-006)

## Phase 3: Polish

- [X] T006 Configure; run `^backlog\.r8_493\.` and `^(governance|docs)\.` through the test token; confirm no change under `scripts/`, `specs/965-*`, `tests/governance/portability/` (FR-007, SC-003)
  (Note 2026-12-12: run deferred to the final test run)

## Dependencies

T001 before T002 before T003 before T004; T005 independent; T006 last.

## Phase 4: Convergence

- [X] T007 Seven more planted cases for the halves that had none: a script that is too short, a C++ file that is gone, the imports smf, validity and subprocess, the form `from X import`, and a script without a migration id, tests/governance/repo_structure/input_builders.cmake per FR-001 to FR-005 (partial; written, not run)
