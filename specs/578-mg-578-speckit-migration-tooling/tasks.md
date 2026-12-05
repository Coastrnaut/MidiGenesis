# Tasks: MG-578 SpecKit migration tooling

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Tests**: required (constitution V, test-first; red-phase log before implementation).
**Real validation**: none for this feature (`real_validation.state` is `not_applicable`); all checks are repository-local.

## Phase 1: Setup

- [X] T001 Record the pre-implementation observation (baseline vs activation vs HEAD record equality, manifest equality) and the activation commit provenance in .autonomy/evidence/MG-578/preflight.txt
- [X] T002 Create the stub module scripts/round3_migration_check.py exposing `audit()` and `main()` that raise NotImplementedError (so tests import and fail red)

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/scripts/test_round3_migration.py with a fixture loader reading the live ledger, manifest, plan texts and the baseline/activation ledgers via `git show` (deep-copied per test)
- [X] T004 Run the new tests against the stub and save the red-phase log to .autonomy/evidence/MG-578/red-phase.log

## Phase 3: User Story 1 - Contiguous IDs (P1)

**Independent test**: live audit reports 581/581; removed or duplicated IDs fail with ID-specific messages.

- [X] T005 [US1] Tests: live audit passes; missing MG-400 fails; duplicate MG-400 fails; out-of-order swap fails; plan heading moved between documents fails ("round1 = 001..136, round2 = 137..301, active = 302..581"); plan heading without its dependency/slug/scope line fails, in tests/scripts/test_round3_migration.py (FR-001, FR-002)
- [X] T006 [US1] Implement the independent per-document plan parser and ID checks in scripts/round3_migration_check.py (FR-001, FR-002)

## Phase 4: User Story 2 - Historical records preserved (P1)

**Independent test**: 301/301 unchanged live; tampering and status resets fail; progress with new evidence is reported as allowed.

- [X] T007 [US2] Tests: tampered scope of MG-010 fails; status reset pass->pending on MG-100 fails; blocked->pending reset fails; MG-301 change allowed and reported; MG-301 identity change fails; MG-200 state change with evidence prefix + new entry allowed and reported; same change dropping a baseline evidence entry fails, in tests/scripts/test_round3_migration.py (FR-003, FR-004)
- [X] T008 [US2] Implement canonical-JSON comparison `json.dumps(record, sort_keys=True, separators=(",", ":"), ensure_ascii=False)` with the data-model decision table in scripts/round3_migration_check.py (FR-003, FR-004)

## Phase 5: User Story 3 - Append matches manifest and plan (P1)

**Independent test**: 280/280 match live; re-appended manifest, slug drift and dependency drift fail.

- [X] T009 [US3] Tests: re-appended manifest fails; activation ledger record differing from manifest fails; manifest header count tampered fails; current Round 3 slug and predecessor drift vs plan fail; Round 3 state progress (pending->in_progress) passes, in tests/scripts/test_round3_migration.py (FR-005, FR-006, FR-007)
- [X] T010 [US3] Implement manifest header, activation equality, identity and plan-field checks in scripts/round3_migration_check.py (FR-005, FR-006, FR-007)

## Phase 6: User Story 4 - Validators and validator-change pins (P2)

**Independent test**: live audit runs both validators; unit tests fail if a Round 3 real gate, new non-mock kind or the owner-review title regresses.

- [X] T011 [US4] Tests: every Round 3 REAL_GATES key maps to a ledger record whose real_validation scope equals the gate text and state is not not_applicable, and every Round 3 record with a sub-gate is in REAL_GATES; each of real-desktop, real-performance, real-recovery, real-midi-device lets MG-302 real_validation pass validate while mock alone is rejected (temp ledger via MG_LEDGER_PATH); render_owner_review title equals the committed docs/round2-owner-review.md first line "# Cumulative owner review (Rounds 1–3)", in tests/scripts/test_round3_migration.py (FR-011)
- [X] T012 [US4] Implement the validator subprocess step (`baseline_check.py check`, `ledger.py validate`), `--no-validators`, CLI options and exit codes 0/1/2 per contracts/cli.md in scripts/round3_migration_check.py (FR-008, FR-009, FR-013, FR-014)
- [X] T013 [US4] Tests: CLI on temp files with a tampered record exits 1 with `FAIL:` and `round3 migration: FAILED`; unknown git revision exits 2, in tests/scripts/test_round3_migration.py (FR-009, FR-013, FR-014)

## Phase 7: Polish and integration

- [X] T014 Register `governance.round3_migration` (PASS_REGULAR_EXPRESSION "round3 migration: OK") and `governance.round3_migration_negative` in tests/CMakeLists.txt (FR-012)
- [X] T015 Run configure, Debug and Release builds, targeted `ctest --preset windows-msvc-release -R "governance\.(round3_migration|ledger_validator|baseline|owner_review|round2_audit)"`, the Qt-free core configure/build and targeted core ctest; save logs to .autonomy/evidence/MG-578/
- [X] T016 Confirm `git status --short .autonomy/ledger.json docs/round3/ledger-append.json` is empty and the audit runs under 30 s; recorded in .autonomy/evidence/MG-578/audit-run.log (SC-003, SC-004)

## Phase 8: Lead update (owner-approved wording edit 51e085d)

- [X] T017 [US3] Merge main; compare the ledger with the CURRENT manifest and accept/report the documented MG-316 wording edit against the de63700 snapshot (WORDING_EDITS + docs/round3/migration.md note) in scripts/round3_migration_check.py (FR-005, FR-015)
- [X] T018 [US3] Tests: live audit reports exactly one allowed MG-316 wording edit; missing migration note fails; slug change on MG-316 fails; undocumented wording edit on MG-317 fails; ledger reverting to the activation wording fails, in tests/scripts/test_round3_migration.py (FR-015)

## Dependencies

T001-T002 -> T003-T004 (red) -> US1..US3 (sequential edits to one script; tests per story first) -> US4 -> T014-T016.

## Parallel opportunities

Limited: all audit code lives in one script and all tests in one module. T001 and T002 can run in parallel.

## Implementation strategy

MVP = US1 + US2 (the MG-578 acceptance "exact contiguous IDs, original historical records unchanged; no resetting statuses"); US3 and US4 complete the append and validator audit.
