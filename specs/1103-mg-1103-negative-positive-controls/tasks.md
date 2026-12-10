# Tasks: Negative and positive controls N1-N4, P1-P2 (MG-1103)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/cli.md, quickstart.md
**Start condition**: pipelined. Implement after MG-1045, MG-1050 and MG-1102 are implemented; P1 after MG-1059.
Research commits the expectation files and P2 notes before the first generator run (FR-005).

## Phase 1: Setup

- [x] T001 Add `tools/evidence/kit/controls/{generate,derange,compare}.cpp` to `tools/evidence/CMakeLists.txt`; register `kit controls generate` and `kit controls compare`
- [x] T002 [P] Register `evidence.r8_kit_ctl_{n1n3,n2n4,p1p2,expect,boundary}` in `tests/evidence/CMakeLists.txt` running `tests/evidence/kit/controls.cmake -DMODE=<name>`, label `evidence`, TIMEOUT 600, pass on exit status only

## Phase 2: Foundational

- [x] T003 Implement the manifest writer `mg.kit.controls/1` and expectation reader `mg.kit.control_expect/1` in `tools/evidence/kit/controls/generate.cpp`; record expectation sha256 and commit at first run; `expectation_missing` → row `not_run`; never write expected values
- [X] T004 [P] Fixtures: acceptance brief (n = 20 locked notes, N_scope = 12, 3 scope checks) and a second dev brief with a distinct lock set under `tests/evidence/kit/controls/briefs/` (research-supplied); expectation files under `tests/evidence/kit/controls/expect/` committed by research before T006 runs — research's texts (a6 draft section 3, research/paper c2b002b01) committed verbatim by engineering in ed662c690 before the first generator run

## Phase 3: US1 N1 and N3 (P1, staged first)

- [x] T005 [US1] Implement N1 (base as output) and N3 (offline baseline output; first k locked notes by onset, track, pitch with pitch < 127, +1; k = 1, 2, 5; `too_few_locks` when fewer than k) in `tools/evidence/kit/controls/generate.cpp`
- [ ] T006 [US1] Implement `kit controls compare` in `tools/evidence/kit/controls/compare.cpp`: rows with expected, product, oracle, verdict; exit 5 on any non-match naming control, brief, field, expected and observed; `expectation_changed` refusal — waits on research fixtures (lead 2026-12-10); the compare code is in tools/evidence/kit/controls/compare.cpp and is exercised by evidence.r8_kit_ctl_dev with value-free stubs (fields compared 0, expectation_changed refusal), the acceptance run needs T004
- [ ] T007 [US1] Test mode `n1n3`: N1 P 20/20, D_lock 0, E 12, 3 checks fail; N3 P 19/20, 18/20, 15/20 and D_lock 2, 4, 10; product and oracle both match; a planted wrong product value fails naming the field; generating twice with the same seed gives equal output sha256 (FR-010); a locked note at pitch 127 is skipped and the next one used — waits on research fixtures (lead 2026-12-10)

## Phase 4: US2 N2 and N4 (P2)

- [x] T008 [US2] Implement the seeded derangement in `tools/evidence/kit/controls/derange.cpp` (`mg.kit.order/1`, retry index+1 up to 64, `derangement_failed`; `derangement_impossible` with fewer than 2 briefs; `n2_identical_locks` refusal) and N2/N4 rows in `generate.cpp`
- [ ] T009 [US2] Test mode `n2n4`: derangement identical for the same seed with 0 fixed points; N2 P < 1 at research's values on every pair; N4 3 of 3 checks fail — waits on research fixtures (lead 2026-12-10)

## Phase 5: US3 P1 and P2 (P2)

- [x] T010 [US3] Implement P2 from research note files and P1 through the MG-1059 operation when registered, else `not_run needs_MG-1059`; P1 D_lock != 0 listed in `p1_defects` without adjustment; P3 row `not_run undefined_in_rev10`
- [ ] T011 [US3] Test mode `p1p2`: P2 E = 0 on the supplied briefs (10 when research supplies them; the dev fixtures run first); P1 `not_run` before MG-1059; P3 row present and `not_run` — waits on research fixtures (lead 2026-12-10)

## Phase 6: Polish

- [ ] T012 Test mode `expect`: missing expectation → `not_run`; changed expectation after first run → `expectation_changed` — waits on research fixtures (lead 2026-12-10); the same two behaviours are already checked on engineering-made dev briefs in evidence.r8_kit_ctl_dev
- [x] T013 Test mode `boundary`: `tools/evidence/kit/controls/**` has no `tests/oracles` include and no `mg_oracle_*` link
- [ ] T014 Run the targeted tests through the test token: `^evidence\.r8_kit_`, `^governance\.`, `^docs\.`; record results here — interim run recorded in Implementation notes; the final run waits on research fixtures (lead 2026-12-10)

## Dependencies

Setup and Foundational first; US1 (N1, N3) before US2 and US3 (staging); US3's P1 waits for MG-1059.

## Parallel examples

T002 and T004 together; US2 and US3 after US1.

## Implementation strategy

MVP: US1 (N1 and N3, SC-001 rows). Then US2, US3.

## Implementation notes (2026-12-10)

- Lead scope 2026-12-10: only the dev-fixture tasks (T001-T003, T005, T008, T010, T013) are done; T004 and the tasks
  that need it wait on research's files. The generator and engineering wrote no expected value.
- Reversible implementation defaults (recorded here, data-model.md and contracts/cli.md):
  - The command is `kit controls` with the positional `generate` or `compare` (mg_evidence command names are at most
    two words); `--expect-commit REV` records the commit the expectation files were read at (the generator starts no
    git process); null when not given.
  - Source operation (clarification 1): MG-1043 `null_base/1` (M4, base unchanged), run in process through the
    registry with the attempt id `control`; the base song is the same operation's output (one note track `base`, a
    conductor track named `control`, 480 PPQ). Briefs are `mg.kit.control_brief/1` with `base_notes` and the oracle's
    case `lock` and `scope` shape, so `cases.json` is read by `mg_oracle_lock` unchanged.
  - N3 changes the brief's base notes and runs null_base again (a copy with only those pitches +1).
  - Extra not_run reasons: `no_scope` (N4 on a brief without a scope), `p2_notes_missing` (no briefs/p2/<id>.json).
  - P1 runs through the registry operation `scoped_regeneration/1` once MG-1059 registers it; until then
    `needs_MG-1059`.
  - Test `evidence.r8_kit_ctl_dev` (added) checks FR-003/004/008/009/010 on engineering-made synthetic briefs with
    value-free expectation stubs (control names only), and the product (kit check) and oracle (mg_oracle_lock) legs
    end to end. The four fixture modes print `SKIPPED:` (SKIP_REGULAR_EXPRESSION) until research's files exist: CTest
    lists them as not run, never passed. Note: the gate-evidence check (tools/repo_check/checks/gate_evidence.cpp
    hostSkipAllowed) refuses a skipped test that is not on its list, so these four skips will refuse gate evidence
    until the fixtures land or the list is amended (lead decision).
  - The test harness builds the product's lock file from the oracle's result as MG-1102's product leg does; a key
    scope check (oracle label `theory`) needs the MG-1049 theory step, not wired: it fails by name.
- Interim targeted run (build/logs/r8-1103-ct1.log): evidence.r8_kit_ctl_boundary and _dev pass (37 checks); n1n3,
  n2n4, p1p2, expect skipped (research fixtures absent).
- Targeted run after the full Release build (build/logs/r8-1103-build2.log; ctest `^(governance|docs|evidence\.r8_kit_|oracle\.lock)`,
  build/logs/r8-1103-ct2.log): 460 tests, 10 failed, all on the lead's known-failure list (r6_cli_reference_complete,
  r6_evidence_build_record, r6_studio_client_catalog, r8_dispositions, r8_loc_census, r8_repo_check_subcommands,
  r8_module_edges, r8_source_paths, r6_studio_catalog_docs, r6_studio_cli_reference); their output names no
  controls file (build/logs/r8-1103-ct3.log). Skipped: the four fixture modes and the two host-skip corpus checks.
