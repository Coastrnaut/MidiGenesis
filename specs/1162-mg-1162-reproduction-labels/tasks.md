# Tasks: MG-1162 reproduction labels

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/reproduce-label.md, quickstart.md
**Tests**: `evidence.reproduce_labels` with planted legs is written first; the forced same-commit, tolerance-never-exact
and failed-entry cases must fail before the rules exist.
**Start condition**: MG-954 passed. Builds through the build token, tests through the test pool, `-j 8` below-normal;
planted legs only; never read `out/r6-holdout` (prune it in any search), never touch the frozen bin-root or run folders;
stop only processes you started.

## Phase 1: Setup

- [ ] T001 Create tests/evidence/reproduce_labels/ with protocol.tsv (header `leg_id\tallowed_origins`; rows W
  `same-host`, A-L1..A-L3 `WSL host and toolchain change`, M-L1..M-L3 `independent (verified)|same-team cross-platform
  (independence not verified)`, from RP-222 §2) and a README.md listing each planted leg and its expected exit code,
  origin, outcome and conflict
- [ ] T002 Add docs/cli/schema/evidence-reproduce-leg.schema.json (`mg.reproduce_leg/1`) with exactly the data-model
  fields: `leg_id`, `origin_label`, `outcome_label`, `source_sha`, `manifest_sha256`, `os`, `toolchain`, `patch_status`
  ("`none` or `patched`"), `input_set`, `input_manifest_sha256`, `log_path`, `log_sha256`, `entry_verdicts`,
  `entry_counts` ("all four keys, zeros included"), `label_conflict` ("`yes` or `no`"), optional
  `macos_build_log_sha256`, `macos_host_record_sha256`

## Phase 2: Foundational

- [ ] T003 Add tools/evidence/reproduce_label.{h,cpp} and the `label` subcommand dispatch in tools/evidence/reproduce.cpp:
  option parsing per contracts/reproduce-label.md, leg input reading (`mg.reproduce_leg_input/1`), track document
  reading, the verdict token map (`reproduced_within_tolerance` -> `reproduced within tolerance`, `not_reproduced` ->
  `not reproduced`; any other token refuses naming the entry), canonical JSON writer, refusal to overwrite or to write
  under `out/r6-holdout`, the frozen bin-root or a run of record (FR-019); add to tools/evidence/CMakeLists.txt
- [ ] T004 Write tests/evidence/reproduce_labels.cmake (`-DMG_EVIDENCE -DCASES -DREPO -DSCRATCH`): it computes
  `git rev-parse HEAD^{tree}` and HEAD in REPO, fills each planted leg template's `source_sha`/`source_tree_hash` (or
  a changed tree for patched legs), runs the command, checks exit code, stdout line and byte-compares the record with
  the expected file; prints `reproduce_labels.cmake: all cases ok`; register `evidence.reproduce_labels` in
  tests/evidence/CMakeLists.txt (LABELS evidence, TIMEOUT 300)

## Phase 3: User Story 1 - one origin label with identity (P1) MVP

**Independent test**: W, WSL, native Linux, macOS unverified, macOS verified and not-run legs give the expected origin
and every identity field.

- [ ] T005 [P] [US1] Planted legs: w-same-host, al1-wsl, linux-native (origin same-team, conflict yes),
  ml1-unverified, ml1-verified (with planted build log and host record files whose sha256 match), not-run,
  windows-off-host (refused, FR-017), ml1-claim-verified-without-shas (refused) under tests/evidence/reproduce_labels/
- [ ] T006 [US1] Implement the origin rule order of FR-016 and FR-015's evidence check (both files hashed and equal to
  the given values; the build log names the leg's `source_sha`) in tools/evidence/reproduce_label.cpp
- [ ] T007 [US1] Implement `label_conflict` from the protocol file (FR-018): `yes` when the origin is not allowed for the
  leg id (`patched`, `not_run` always allowed) or the id is absent

## Phase 4: User Story 2 - patched is never same-commit (P1)

**Independent test**: patched leg -> `patched`/`unavailable`; `--claim-origin same-commit` on it is refused naming the
patch.

- [ ] T008 [P] [US2] Planted legs: patched-by-list, patched-by-tree, patched-with-failed-entry, missing-tree-hash
  (refused), unknown-commit (refused), patched-claim-same-commit and patched-claim-same-host (both refused)
- [ ] T009 [US2] Implement patch detection (FR-009: applied patches listed, or `source_tree_hash` differs from
  `git rev-parse <source_sha>^{tree}` via `runGit` in `--root`) and `--claim-origin` refusal (story 2, FR-004)

## Phase 5: User Story 3 - one outcome label from entry verdicts (P1)

**Independent test**: exact, tolerance, failed, zero-entries and missing-inputs legs give the stated outcome.

- [ ] T010 [P] [US3] Planted track documents and legs: all-reproduced (exact), one-within-tolerance (tolerance),
  one-failed (failed), one-not-reproduced (failed), zero-entries (unavailable), inputs-missing (unavailable),
  unknown-verdict (refused naming the entry)
- [ ] T011 [US3] Implement the outcome rule order of FR-016, `entry_verdicts` (one per compared entry) and
  `entry_counts` (all four keys) in tools/evidence/reproduce_label.cpp

## Phase 6: Polish

- [ ] T012 Run targeted tests: `^evidence\.reproduce_labels$`, `^evidence\.r7_reproduce(_tracks)?$`,
  `^(governance|docs)\.` and the evidence suite; save logs in specs/1162-mg-1162-reproduction-labels/evidence/
- [ ] T013 Send research the field names and label values (one written record from the planted W leg) for the RP-222
  receipts, through the lead (no edit of research files)

## Dependencies

T001-T002 -> T003-T004 -> US1 (T005-T007) -> US2 (T008-T009) -> US3 (T010-T011) -> Polish. The planted cases of each
story are added before its rule code and must fail first.

## Parallel examples

T005, T008 and T010 (fixture files) can be written together after T004.

## Implementation strategy

MVP is US1 (origin labels with identity). US2 closes the patched loophole; US3 adds the outcome label research needs to
fill the receipts without overrides.
