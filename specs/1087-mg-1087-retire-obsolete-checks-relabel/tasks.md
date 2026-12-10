# Tasks: Retire obsolete checks and relabel (MG-1087)

**Input**: Design documents from `specs/1087-mg-1087-retire-obsolete-checks-relabel/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md

**Tests**: required by the spec (SC-001..SC-003 name CTest tests).

**Scope rule (every task)**: no real governance check is retired or relabelled; no preset filter, gate regex, real
label, real registration, gated spec, frozen/registration/deviation record or pinned doc is changed.

## Phase 1: Setup

- [X] T001 Create tests/governance/retirement.json: `{"schema": "mg.r8.retirement/1", "note": ..., "retired": [], "relabels": []}` (real table empty; note says real retirement waits for X06 and owner/research disposition)

## Phase 2: Foundational

- [X] T002 In tools/repo_check/checks/retirement.cpp read the json-v1 list (governance.* registered set; input errors as MG-1004), the retirement table and the disposition table (`--table`, `--dispositions` overrides); validate rows per data-model.md: retired row "test `governance.*`", "former_disposition exactly `retire-candidate`", "historical_paths non-empty array of non-empty relative paths without `..`", "protects non-empty; `none` when purely historical", "replacement empty iff protects is `none`", "approved non-empty", "retired_by `MG-` id"; relabel row "from", "to", "reason non-empty", "relabelled_by `MG-` id"; sorted, unique; a name both retired and relabelled is BAD

## Phase 3: User Story 1 - Removed historical path does not fail the policy (P1)

**Independent test**: `governance.r8_retirement_selftest` (SC-001, R8F03-AC01).

- [X] T003 [US1] Implement in tools/repo_check/checks/retirement.cpp: STILL-REGISTERED, STALE-DISPOSITION, UNGUARDED (replacement not registered, disposition not keep/migrate-to-typed-data, replacement retired or the same test), absent historical paths counted (never a defect), the OK/FAILED summary lines
- [X] T004 [US1] Self-test in tools/repo_check/checks/retirement.cpp: planted AC01 case (old RC1 markdown `docs/lab/rc1/old-notes.md` absent, `governance.old_rc1_text` retired with `governance.rc1_invariant` replacement kept) → OK with 1 absent path; negatives UNGUARDED (unregistered replacement; undecided replacement), STILL-REGISTERED, STALE-DISPOSITION; BAD cases; input errors

## Phase 4: User Story 2 - Relabel and stale references (P1)

**Independent test**: `governance.r8_retirement_selftest` relabel/stale cases and `governance.r8_retirement_tl009` (SC-002).

- [X] T005 [US2] Implement relabel checks (STILL-REGISTERED for `from`, MISSING-TARGET for `to`, STALE-DISPOSITION for `from`) and STALE-REFERENCE whole-word scan of CMakePresets.json, cmake/**, .github/workflows/**, tests/**/CMakeLists.txt, tests/**/*.cmake (tracked file list; never docs/, specs/, out/; tables exempt) in tools/repo_check/checks/retirement.cpp, with self-test cases (preset naming an old name; `governance.a` not matching `governance.a_b`)
- [X] T006 [US2] Create tests/r6/process/retired_names.cmake with `mg_retired_names(table out)` (FATAL_ERROR on missing file, wrong schema, non-array lists)
- [X] T007 [US2] In tests/r6/process/test_lists_per_area.cmake include the helper and remove the recorded names from `_missing` before TL-009 (table `${ROOT}/tests/governance/retirement.json`, overridable with -DRETIREMENT=)
- [X] T008 [US2] Create tests/governance/r8/retirement_tl009.cmake: planted snapshot/listing/table; recorded retired and relabelled names dropped, unrecorded name still missing; malformed tables refused (child cmake -P run fails)

## Phase 5: User Story 3 - The real table is valid and empty (P2)

**Independent test**: `governance.r8_retirement` (SC-003).

- [X] T009 [US3] Create tests/governance/r8/retirement_list.cmake (live `ctest --show-only=json-v1` → `mg_repo_check retirement --tests`)
- [X] T010 [US3] Register governance.r8_retirement, governance.r8_retirement_selftest and governance.r8_retirement_tl009 in tests/repo_check/batches/r8-g19.cmake; add keep rows for them to tests/governance/dispositions.json

## Phase 6: Polish

- [X] T011 Build mg_repo_check through the build token; run `^governance\.(r8_retirement|r6_test_lists_per_area|r8_dispositions)` (r6_test_lists_per_area is the real-snapshot guard for FR-005) and `^(governance|docs)\.` through the test token; record results here
- [X] T012 SC-004: `git diff --stat <base>..HEAD` lists only plan files, the group's spec folders and MG-1086's files

## Dependencies

T001-T002 first; US1 (T003-T004) before US2 (T005 shares the file); T006-T008 independent of T003-T005 [P];
US3 after T002. T011-T012 last.

## Implementation strategy

MVP: US1 (the AC01 policy). Then US2 and US3.

## Results (2026-12-10, slot-2 Ninja Release, test token)

- Built mg_repo_check and the Release tree through the build token (503/503, exit 0).
- `governance.r8_retirement` passed (`retirement: OK (0 retired, 0 relabelled, 0 historical paths absent)`),
  `governance.r8_retirement_selftest` passed (AC01 planted case and every negative), `governance.r8_retirement_tl009`
  passed (8 cases), `governance.r6_test_lists_per_area` passed (real-snapshot guard, unchanged result),
  `governance.r6_repo_check_batch_parity` passed (parity record tests/repo_check/parity/r8-g19.json),
  `governance.r6_test_honesty` passed (honesty entry r8-g19-drivers).
- `governance.r8_dispositions` still fails with the known integ problems only; the three new rows raise no MISSING,
  STALE or BAD line.
- SC-004: see converge (no real retirement row, no preset/gate/label change, no gated spec, frozen, registration or
  deviation record touched).

## Phase 7: Convergence

- [X] T013 Add planted self-test cases for a relabel whose old name is still registered (STILL-REGISTERED) and still has a disposition row (STALE-DISPOSITION) in tools/repo_check/checks/retirement.cpp per FR-006 (partial)

## Convergence results (2026-12-10)

- T013 done: retirement self-test 32 cases OK. `governance.r7_test_oracle_allowlist` needed the TL-009 include declared
  (ALLOW_INCLUDES tests/r6/process/retired_names.cmake in tests/governance/CMakeLists.txt); passes after the change.
- Final `^(governance|docs)\.` run: 408/413 passed; the 5 failures (r7_test_oracle_allowlist, fixed and re-run green
  since; r6_evidence_build_record, r8_dispositions, r8_spec_readers, r8_loc_census) are the known integ failures.
- Re-converge: no remaining gap.
