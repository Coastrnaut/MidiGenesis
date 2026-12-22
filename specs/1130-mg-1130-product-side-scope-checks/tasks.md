---

description: "Tasks for MG-1130: product-side scope checks"
---

# Tasks: MG-1130 product-side scope checks

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/kit-check.md, quickstart.md

**Tests**: requested by the acceptance (oracle agreement, planted failing checks).

## Phase 1: Setup

- [X] T001 Keep `specs/1130-mg-1130-product-side-scope-checks/RESUME.md` current (deleted in the last commit)

## Phase 2: Foundational

- [X] T002 Read the S-2 base (`tests/evidence/kit/verify/g/base.hex`) with `kit check --tuples` and record which track
  and range give N_base 40 and N_scope 10, and which program, pitch range and density the G outputs meet

## Phase 3: User Story 1 - The product scores the scope by itself (P1)

- [X] T003 [US1] In `tools/evidence/kit/verify/check.cpp` parse `scope {track, start, end}` and `scope_checks [{id,
  kind, targets}]`; refuse `N_base`, `N_scope`, `pass`, unknown kinds, missing targets, a scope without `track`, a
  range that is not a whole number of bars (`locks_invalid`)
- [X] T004 [US1] Compute N_base, N_scope, bars and every verdict (`program`, `pitch_range`, `notes_per_bar` exact,
  `bar_count`, `key` with KK/NotesOnly/Count) in `tools/evidence/kit/verify/check.cpp`; report `scope_checks [{id,
  kind, pass}]` (key: `pc_counts`, `key`, `tied`), `checks {id: pass|fail}`, `scope_track_present`
- [X] T005 [US1] Update the header comment of `tools/evidence/kit/verify/check.cpp` (S11-8 now computed)

## Phase 4: User Story 2 - The oracle comparison covers the scope fields (P1)

- [X] T006 [US2] `tests/oracles/lock/ProductLeg.cmake`: write the case's scope verbatim (track, range, checks; key
  target from `expect.key`), no N_base/N_scope/pass; compare `N_base`, `N_scope`, `E_max` and `checks.<id>`; run G21
  and compare `pc_counts` and the key label; a planted `key` must not be the product's
- [X] T007 [US2] `tests/oracles/lock/PROTOCOL.md`: Product leg and Not compared updated; S11-8 open item closed with
  "no study claim cites S11-8 before MG-1130 passes"

## Phase 5: User Story 3 - Existing kit evidence keeps its values (P2)

- [X] T008 [US3] Rewrite `tests/evidence/kit/verify/g/*/locks.json` and `tests/evidence/kit/verify/t/locks-*.json` to
  scope tracks and check kinds (values from T002), typed expected values unchanged
- [X] T009 [US3] `tests/evidence/kit/controls.cmake`: the lock-file writer copies the case scope and checks verbatim
- [X] T010 [US3] `tests/evidence/kit/verify.cmake` check mode: N_base 40 and N_scope 10 come out; refusal rows (N_base,
  N_scope, pass, unknown kind, partial bars); one passing and one failing target per kind on a G output; key rows on
  the G21 files

## Phase 6: Polish

- [X] T011 Build `mg_evidence mg_kit_hex2bin mg_oracle_lock mg_oracle_smf mg_oracle_theory`; run
  `^(evidence\.r8_kit_(ver|ctl)_.*|oracle\.lock_contract|governance\.oracle_independence)$`
- [X] T012 Interface index regenerate/check if the schema set changed; delete RESUME.md

## Dependencies

T002 before T008/T010; T003-T004 before T006-T010.

## Parallel examples

T007 (docs) beside T003-T004.

## Implementation strategy

MVP: T003-T004 with T006 (agreement shown), then the fixture rewrites.
