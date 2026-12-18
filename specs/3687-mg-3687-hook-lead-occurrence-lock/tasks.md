# Tasks: MG-3687 hook and lead occurrence lock

**Input**: spec.md, plan.md, contracts/lock.md, quickstart.md
**Tests**: requested (core.occurrence_lock, cli.occurrence_lock, a planted runner case).

## Phase 1: Setup

- [x] T001 Declare the API in include/midigenesis/mgl/occurrence_lock.h:
  - the schemas `mg.chart.occurrence-lock/1` and `mg.chart.lock-check/1`;
  - `makeLock(sidecar, sidecarText, lead, hooks, optional anchors {json, text, phrases})`;
  - `checkLock(lock, lockText, joins)`.

## Phase 2: Foundational

- [x] T002 Implement makeLock in src/mgl/occurrence_lock.cpp. It refuses with `chart.lock.invalid` when:
  - the file is not a sidecar;
  - the lead lane is not in the rows;
  - a hook is unknown or duplicate, or there are no hooks;
  - a hook is outside the lead lane, unless a named phrase has role "quote" (then any lane);
  - a phrase is missing or has a role other than hook, answer or quote;
  - the anchors file does not parse with identityAnchorsFromJson.

  Output: hooks sorted by logical_id, phrases sorted, deterministic bytes.
- [x] T003 Implement checkLock in src/mgl/occurrence_lock.cpp:
  - a malformed lock or join, or no joins, gives `chart.lock.invalid`;
  - a chain break gives `chart.lock.stale`. The first join's before_sha256 must equal the lock's sidecar_sha256, and
    each later join's before_sha256 must equal the previous join's after_sha256;
  - otherwise it lists every occurrence whose logical_before is locked, as `chart.lock.occurrence_changed`;
  - lock_sha256 is the sha256 of lockText.

## Phase 3: User Story 1 - make a lock (P1)

- [x] T004 [US1] Add the `occurrences lock` subcommand to src/cli/main.cpp (options sidecar, lead, hook*, anchors,
  phrase*, out; exits 0/5/2/3; `--out` must not exist) and update the usage text.
- [x] T005 [P] [US1] Add the lock cases to tests/core_standalone/occurrence_lock_check.cpp: valid, unknown id, duplicate,
  wrong lane, bad lead, anchors phrase role and determinism. Register `core.occurrence_lock` in
  tests/catalog/CMakeLists.txt.

## Phase 4: User Story 2 - refuse before scoring (P1)

- [x] T006 [US2] Add the `occurrences lock-check` subcommand to src/cli/main.cpp (lock, join+ repeated in order,
  optional out; exits 0 pass, 5 refused with the record printed, 2, 3).
- [x] T007 [P] [US2] Add the check cases to tests/core_standalone/occurrence_lock_check.cpp: changed, removed, trimmed,
  an unlocked lead-lane note, an unlocked lane, an added note, a stale first join, a broken chain and a two-join chain
  that passes.
- [x] T008 [US2] Add tests/cli/occurrence_lock.cmake as `cli.occurrence_lock` in tests/cli/CMakeLists.txt. On the funk
  fixture it runs export, chart-morph of one note, lineage export, join, then lock on the changed note (exit 5) and lock
  on an untouched note (exit 0).
- [x] T009 [US2] Allow `occurrence_lock` {path, sha256} in plan_scopes in scripts/experiments/review/review_evidence.py,
  checking the shape only. No rule function changes.
- [x] T010 [US2] Add the runner hook to scripts/experiments/review/chart_review.py:
  - pin check through ev.file_hash;
  - a base sidecar export once per run;
  - after each applied or cached step and after a lane replace: a lineage export and a join, or a carried sidecar when
    the bytes are unchanged, or `chart.lock.untraced`;
  - one lock-check before runner.score;
  - a refusal raises ValueError with the code.

  It does nothing without the plan field.
- [x] T011 [US2] Add the planted runner case scripts/experiments/review/tests/occurrence_lock_test.py (funk-002, a BASS
  section 3 edit: a locked edited note is refused before scoring, a locked untouched note passes with the same scores as
  no lock, and a wrong pin is refused). Register it as `cli.occurrence_lock_review` in tests/cli/CMakeLists.txt.

## Phase 5: Polish

- [x] T012 [P] Add a docs/cli/README.md section "Occurrence locks (`occurrences lock`, MG-3687)".
- [ ] T013 Run the targeted tests (occurrence, review, morph and experiment suites, cli.chart_accept,
  governance.r7_thin_wrappers) and `ctest --preset agent-ninja-product`.

## Dependencies

T001 -> T002 and T003 -> T004 to T008. T009 -> T010 -> T011. T012 is independent. MVP: US1 and US2 through T008.

## Phase 6: Convergence

- [x] T014 Add planted cases for the runner's `chart.lock.untraced` refusal and for the pass of an unchanged step with no trace to scripts/experiments/review/tests/occurrence_lock_test.py per SC-001/FR-004 (partial)
