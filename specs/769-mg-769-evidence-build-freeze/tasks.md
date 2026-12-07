# Tasks: Evidence build freeze (MG-769, R6-230)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/evidence-build-cli.md, quickstart.md
**Tests**: required (test-first): `governance.r6_evidence_build_record`, `governance.r6_evidence_build_after_products`,
`governance.r6_evidence_build_configurations`.
**Where**: implement runs in a warm build slot (absolute slot path), after slot-3 has finished MG-763, MG-767 and
MG-768; Release only, `-j 8` below normal through the build token; never a Debug or core preset build in the slot.
**Never**: open, list, read or hash anything in `{main}/out/r6-holdout` or its backup; edit this specs/ folder after
the gate; add a build input (src/, include/, cmake/, CMakeLists.txt outside tests/, CMakePresets.json).

## Phase 1: Setup

- [X] T001 Merge main into the slot branch at Step 0 in one commit (this is not the freeze commit when the freeze preconditions do not yet hold; the freeze commit is the main commit merged in T015)
- [X] T002 Create docs/lab/engineering/rounds/round6/evidence-build-preconditions.json (schema `midigenesis.r6.evidence_build_preconditions.v1`, `source` "amendment 2026-12-06 Part A", `ids` MG-890 sep/1 voice separation in the realised-notes cadence checker, MG-891 studio analyze/snapshot --engine-mode with a seams block, MG-894 MG-653 ENERGY velocity-ramp fix, MG-895 studio composite equal to the legacy MG-086 composite)

## Phase 2: Foundational

- [X] T003 Write the shared planted-repository builder tests/r6/evidence_build/planted.py (stdlib: `git init` repositories with commits touching chosen paths, planted ledgers with an MG-769 entry of N predecessors and source revisions, planted evidence-build records per data-model.md, all under the `--scratch` folder)
- [X] T004 Register the three tests in tests/r6/experiments.cmake (python -I, `--scratch ${CMAKE_BINARY_DIR}/r6_evidence_build`, the slot CLI paths for the configurations test, PASS_REGULAR_EXPRESSION `evidence build <check>: OK`, LABELS governance, TIMEOUT 300); re-run `cmake --preset` for the slot after the edit

## Phase 3: User Story 3 - The freeze stays true (P1)

Goal: build-input changes after the freeze and open predecessors are caught. Independent test: the two checks on
planted repositories and ledgers.

- [X] T005 [P] [US3] Write tests/r6/evidence_build/test_evidence_build_record.py first (fails before T007): planted repo with a record then a commit touching src/ -> `build_input_after_freeze` naming commit and path; commits touching include/, cmake/, CMakePresets.json and a top-level CMakeLists.txt each fail; commits touching only docs/, tests/CMakeLists.txt, tests/**/x.cmake or scripts/experiments/ pass; a newer record after the change passes; an unknown source_commit -> `history_missing`; no record -> `pre_freeze` OK; then the live check on the repository root
- [X] T006 [P] [US3] Write tests/r6/evidence_build/test_evidence_build_after_products.py first (fails before T008): planted ledger with 97 predecessors where only the 97th has a revision that is not an ancestor -> `predecessor_open` naming it; a predecessor without source_revision -> named; a later precondition id (MG-890) missing from the ledger or pending -> named; record `checked` list differing from ledger plus preconditions -> `checked_list_differs`; all ancestors -> OK; no record -> `pre_freeze`; then the live check
- [X] T007 [US3] Implement `evidence.py build-check record` in scripts/experiments/evidence.py per contracts/evidence-build-cli.md (build inputs exactly: `src/`, `include/`, `cmake/`, `CMakePresets.json`, any `CMakeLists.txt` not under `tests/`)
- [X] T008 [US3] Implement `evidence.py build-check after-products` in scripts/experiments/evidence.py (full MG-769 predecessor list from the ledger plus evidence-build-preconditions.json ids; `pass` with source_revision ancestor of source_commit, `not_applicable` accepted without revision)

## Phase 4: User Story 2 - Runs of record only on the recorded build (P1)

Goal: wrong builds refused, same-version rebuilds accepted. Independent test: planted records against the slot CLIs.

- [X] T009 [US2] Write tests/r6/evidence_build/test_evidence_build_configurations.py first (fails before T010): planted complete record -> OK; each missing field -> `record_incomplete`; fp-fast-probe without `/fp:fast` or with fp_mode `precise`, or release with `/fp:fast` -> `fp_split_wrong`; core-release with qt true -> `qt_split_wrong`; differing compiler strings -> `compiler_differs`; source_worktree or build_tree outside `out/r6-evidence/<source_commit>/` (planted slot path) -> `built_outside_bin_root`; parser decision other than merged or excluded -> `parser_inputs_undecided`; a drive-letter or other absolute path anywhere in the record -> `absolute_path_in_record` (FR-015); runner: a planted bin-root with copies of the slot's midigenesis.exe and midigenesis_studio_core.exe and a record built from their own `--version --json` is accepted by `run_experiment.check_evidence_build` although the recorded binary_sha256 differ, and the same record with another source_commit is refused with a reason starting `wrong_build`; no record -> `pre_freeze` for the live part
- [X] T010 [US2] Implement `evidence.py build-check configurations` in scripts/experiments/evidence.py (fields of data-model.md "Configuration": `fp_mode` "`fast` for fp-fast-probe, `precise` otherwise", `qt` "true for release and fp-fast-probe, false for core-release", `compiler` "equal across configurations", `bin_dir` "`out/r6-evidence/<source_commit>/<name>`", `build_tree` "`out/r6-evidence/<source_commit>/trees/<name>`"; reuses run_experiment.check_evidence_build for the runner part)

## Phase 5: User Story 1 - One recorded evidence build (P1)

Goal: the freeze command and the record. Independent test: preconditions and refusals on planted roots; the real
freeze once.

- [X] T011 [US1] Add planted cases for `build-freeze --check-only` to tests/r6/evidence_build/test_evidence_build_after_products.py first: open predecessor -> `refused_preconditions` listing every open id; MG-891 absent from the ledger -> refused naming it; tempo decision neither merged nor excluded -> `refused_parser_inputs`; commit not on main -> `refused_commit_not_on_main`; all met -> `preconditions_ok`; a static scan of scripts/experiments/evidence.py and tests/r6/evidence_build/ finds no reference to `r6-holdout` or the holdout backup folder
- [X] T012 [US1] Implement `evidence.py build-freeze` in scripts/experiments/evidence.py per plan §Design 1-3 and the contract: preconditions read at the freeze commit; detached worktree `out/r6-evidence/<commit>/src`; per configuration configure (`cmake --preset windows-msvc -B trees/<cfg>` or `windows-msvc-core`; CXXFLAGS removed except fp-fast-probe with `CXXFLAGS=/fp:fast` in a fresh tree), build (`start /belownormal /wait /b cmake --build trees/<cfg> --config Release -j 8 --target <clis>`, 3 h bound per step), copy `trees/<cfg>/Release/` to `<cfg>/`, logs under `logs/`; record per data-model.md (relative paths only, only the sha256 of tests/fixtures/r6/holdout/sealed.sha256); worktree removed at the end; `--rebuild` compares version fields only
- [X] T013 [P] [US1] Document `build-freeze` and `build-check` in the evidence.py docstring and scripts/experiments/README.md (two usage lines each)
- [X] T014 [US1] Run the slot Release build and the three named tests (pre-freeze: planted self-tests pass, live parts `pre_freeze`); commit (done before the freeze: slot Release build, the three tests pass with planted self-tests and live parts `pre_freeze`; tests/r6/evidence_build/ added to the no-python-tooling allow-list)
- [ ] T015 [US1] FREEZE GATE (stays unticked until it really holds): freeze only after MG-890, MG-891, MG-894, MG-895 and MG-897 (E44 engine-family factor, owner decision 2026-12-06 "Want 480") pass, and after every ledger predecessor of MG-769 (the full generated list of 97 ids: MG-644 ... MG-652, including MG-763, MG-767, MG-768, MG-747, MG-748, MG-749, MG-752, MG-760 and MG-766, still pending at writing) has passed and is recorded on main; then merge main into the branch once more (that merged main commit is the freeze commit, FR-012) and confirm with `python -I scripts/experiments/evidence.py build-freeze --check-only` -> `preconditions_ok` on it (open: MG-747/748/749/752/763/767/768 and MG-890/891/894/895/897 not passed on main at implement (2026-12-06); `build-freeze --check-only` on main reports refused_preconditions)
- [ ] T016 [US1] Run the freeze once from the slot through the build token: `cmake -P cmake/build_token.cmake -- python -I scripts/experiments/evidence.py build-freeze` -> outcome `frozen`; commit docs/lab/engineering/rounds/round6/evidence-build.json (no build input in the commit) (open: needs T015)
- [ ] T017 [US1] Same-version rebuild check: `build-freeze --rebuild` for one configuration (release) -> `rebuild_matches` with differing binary sha256 recorded in the evidence (open: needs the T016 record)

## Phase 6: Polish and evidence

- [X] T018 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_evidence_build_record|governance\.r6_evidence_build_after_products|governance\.r6_evidence_build_configurations)"` gives Total Tests: 3 (agent-ninja-release -N: Total Tests: 3)
- [ ] T019 Run the three named tests after the freeze (live parts `ok`, not `pre_freeze`) and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` (open: needs the T016 record (before it the three tests pass with live parts pre_freeze))
- [ ] T020 Core-release check: the gate builds and tests the Release core (agents never build the core presets); the record's core-release configuration reports `qt: false` (open: needs the T016 record)
- [ ] T021 Write .autonomy/evidence/MG-769/evidence-build-check.json (each command, exit code, outcome, log sha256, freeze commit, revision); never commit it (open: needs the freeze)
- [X] T022 Checklist count: `grep -c "\- \[ \]" specs/769-mg-769-evidence-build-freeze/checklists/*.md` prints 0 for every file
- [ ] T023 Full Release ctest after the final `git merge main`, then the final report (freeze commit, bin-root, outcomes, test counts) to the lead (pre-freeze part run: full Release ctest on 39e6412a8 after the final main merge, 1702/1703, the one failure governance.r6_premerge_freshness on wall-clock under load (10.6 s vs 10 s) and the rebuilt test_studio plus the three MG-769 tests rerun green; stays open for the post-freeze run and report)

## Dependencies

- T001-T004 before every story. US3 (T005-T008) and US2 (T009-T010) are independent of each other; US1's freeze
  (T015-T017) needs US2 and US3 done, since the checks validate the record it writes.
- T015 blocks T016-T017 and T019-T021: no freeze, record or pass before MG-890, MG-891, MG-894, MG-895 and every
  ledger predecessor have passed.
- Test tasks precede their implementation tasks (T005 before T007, T006 before T008, T009 before T010, T011 before
  T012).

## Parallel examples

- T005 and T006 (different test files).
- T013 beside T014 (docs only).

## Implementation strategy

MVP: US3 and US2 checks with planted self-tests (safe to merge before the freeze, live parts `pre_freeze`), then US1's
freeze command; the freeze itself (T015-T017) is the last step once every precondition holds.
