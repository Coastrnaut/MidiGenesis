# Tasks: Entry retirements, kit-operation migration and the recovery invariant (MG-1085)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/retirement.md](contracts/retirement.md), [quickstart.md](quickstart.md)

Start X06, after MG-1016, MG-1043, MG-1044, MG-1046 and MG-1082. Builds and tests through the build and test tokens.
Offline only; loopback stand-in only; no registered run, provider call, `real_validation` or `out/` read. Never edit
`frozen.json`, out-repo manifests, gated `specs/`, `.autonomy/`, `tools/ledger/repath.cpp`; never walk holdout paths.

## Phase 1: Setup

- [ ] T001 Write `specs/1085-mg-1085-entry-retirements-kit-migration/evidence/retire-plan.tsv`: for each crosswalk id, the result of MG-1015's retirement query (allowed or the named reason), and for allowed ids every file under `scripts/experiments/eNN/`, `tools/evidence/entries/eNN.cpp`, `tests/r6/eNN/`, `tests/evidence/entries/eNN/` with `remove`, `keep-shared` (linked by a kept entry or operation) or `kept-registration` (repath.cpp list or a path a tracked frozen.json names)
- [ ] T002 Capture `mg_ledger registration-unchanged` base commit and the `ctest -N` test names into `evidence/before/`

## Phase 2: Foundational

- [ ] T003 Add `tools/evidence/retired_history.cpp` and the `mg_evidence entry retired [--verify-history]` command (contracts/retirement.md): reads `tests/evidence/entries/crosswalk/retired.tsv` (columns `entry path sha256 historical_commit frozen_sha256 state`, state `removed` or `kept-registration`, commit 40 hex digits); per row `ok`, `mismatch`, `missing` or `not-verified` (no Git, not a work tree, shallow); exit 0/1/2
- [ ] T004 Register `evidence.r8_retired_history` and `evidence.r8_retired_history_selftest` (planted rows: wrong sha256, missing path at commit, short commit, unknown entry, frozen sha256 mismatch) in `tests/evidence/CMakeLists.txt`
- [ ] T005 Make the registry readers in `tools/evidence/experiments.cpp` join `retired.tsv` so a retired id lists as `retired <commit>` and the scripts-tree hash still covers the kept entries; any comparison of that hash with a frozen value is made against the tree at the frozen commit (history), never the live tree, so removals cannot change a frozen comparison

## Phase 3: User Story 1 - approved entries retire (P1)

**Independent test**: `evidence.r8_retired_history` passes; removed files gone; registration list unchanged.

- [ ] T006 [US1] For each `remove` row of T001 delete the file with `git rm` and drop its test registrations (`tests/r6/CMakeLists.txt`, `tests/evidence/entries/CMakeLists.txt`); leave `keep-shared` and `kept-registration` rows in place
- [ ] T007 [US1] Write one `retired.tsv` row per file of each retired id (sha256 from commit `3190b5597e03c27e7654af6060f7b9c455e4675c`, frozen sha256 from `scripts/experiments/frozen.json`); confirm each retired crosswalk row already names MG-1085 as successor (MG-1015 FR-005) and `evidence.r8_crosswalk` passes (FR-010)
- [ ] T008 [US1] Run `mg_ledger registration-unchanged --base <T002 commit>`; for E43 and E63 confirm no holdout path appears in any command line or log

## Phase 4: User Story 2 - kit-operation migration (P1)

**Independent test**: six operations listed; each parity test passes and each negative is refused.

- [ ] T009 [P] [US2] Add operations `entry_e03_adherence/1`, `entry_e07_export_roundtrip/1`, `entry_e26_bundle_census/1`, `entry_e32_near_duplicate/1`, `entry_e59_trivial_controls/1`, `entry_e65_genre_adherence/1` under `tools/evidence/kit/ops/` and register them through MG-1043's registry with `source_entry`
- [ ] T010 [P] [US2] Add fixtures under `tests/evidence/kit/ops/<op>/` with expected values copied by hand from `docs/lab/engineering/rounds/round7/equivalence/eNN.md` (or its MG-1195 mapped path), citing path and commit, and one planted negative each; register `evidence.r8_kitop_<op>` tests; a redesign needs a note with research approval in `evidence/redesigns.md`
- [ ] T011 [US2] After T010 passes, retire each kit-operation entry's entry form through T006-T007

## Phase 5: User Story 3 - recovery invariant (P1)

**Independent test**: 0 duplicates after kill and restart; the resend mutant fails.

- [ ] T012 [US3] Add `tests/evidence/recovery/` with a planted two-request operation and a loopback stand-in that logs request ids; register `evidence.r8_recovery_no_resend`: start `mg_evidence kit run`, kill it at each MG-1044 pause point (`after-send-before-record`, `after-record-before-terminal`), run `kit recover`, rerun, and require each request id received exactly once and the uncertain request marked, not resent
- [ ] T013 [US3] Apply a local mutant that resends the uncertain request, run the test once, record the failure in `evidence/mutation.txt`, revert (mutant not committed)

## Phase 6: Polish

- [ ] T014 Build Release; confirm `evidence.r8_recovery_no_resend` finishes under 60 s; through the test token run `ctest -R "^evidence\.r8_|^(governance|docs)\."` and the tests of touched folders; all pass; `git diff --stat <T002 commit>` shows no change to `frozen.json`, `.autonomy/`, other `specs/` folders or holdout paths; write quickstart results to `evidence/quickstart.txt`

## Dependencies

T001-T002 first; T003-T005 before any removal; US1 (T006-T008) and US3 (T012-T013) independent after Phase 2; T011
after T010. T014 last.

## Implementation strategy

MVP: Phase 2 and US1 (history check, then retirements). Then US3 (the AC06 invariant), then US2.
