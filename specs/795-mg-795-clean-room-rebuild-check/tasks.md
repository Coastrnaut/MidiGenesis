# Tasks: Clean-room rebuild check

**Input**: Design documents from `specs/795-mg-795-clean-room-rebuild-check/`
**Prerequisites**: plan.md, spec.md, data-model.md, contracts/cleanroom.md, research.md, quickstart.md
**Tests**: required (test-first); named tests `governance.r6_cleanroom_compare`, `governance.r6_cleanroom_planted_diff`.
Builds use `agent-ninja-release` through the build token; no core-release build (B6).

## Phase 1: Setup

- [X] T001 Create tests/r6/pipeline/cleanroom/ with cleanroom_common.py (bundle-pair builder from tests/r6/pipeline/bundle/fixture-run, run helper for `evidence.py cleanroom`, report())
- [X] T002 Register governance.r6_cleanroom_compare and governance.r6_cleanroom_planted_diff in tests/r6/experiments.cmake (PASS_REGULAR_EXPRESSION "r6_cleanroom_<name>: OK", TIMEOUT 900) and add both to tests/r6/end_user_paths/honesty-reasons.json

## Phase 2: Foundational

- [X] T003 Add the `cleanroom` command and argument rules (exactly one of `--candidate`/`--commit`, `--reference` required, `--dev-bin` only with `--commit`; violations exit 2) to scripts/experiments/evidence.py

## Phase 3: User Story 1 - Two bundles are compared content-first (P1)

**Goal**: comparator with verdicts `identical`/`content_differs`/`invalid_bundle` and environment field diffs.
**Independent test**: governance.r6_cleanroom_compare.

- [X] T004 [US1] Write tests/r6/pipeline/cleanroom/test_cleanroom_compare.py: identical pair, binary-hash-only pair (field `binary_sha256_informational` named as environment), run-log/timestamp-only pair, report files equal stdout, golden summary tests/r6/pipeline/cleanroom/compare-golden.json; see it fail
- [X] T005 [US1] Implement compare in scripts/experiments/evidence.py: verify both bundles (MG-791), content differences (offset = common prefix length, or missing side), environment field diffs (dotted JSON paths, `.jsonl` line index, else `bytes`); verdict `identical` only with equal content roots and no content difference
- [X] T006 [US1] Write cleanroom-report.json (sorted keys, LF, schema `midigenesis.r6.cleanroom_report.v1`) and cleanroom-report.md atomically to the report folder (default out/cleanroom/compare-report/); no absolute path in the report
- [X] T007 [US1] Create tests/r6/pipeline/cleanroom/compare-golden.json from the identical and binary-hash cases and make T004 pass

## Phase 4: User Story 2 - A planted content change is named (P1)

**Goal**: planted content changes named; the dev clean-room lifecycle leaves the main checkout unchanged.
**Independent test**: governance.r6_cleanroom_planted_diff.

- [X] T008 [US2] Write tests/r6/pipeline/cleanroom/test_cleanroom_planted_diff.py: changed byte (file and offset), removed file, added file, invalid bundle (`invalid_bundle`), exit 3/5/2 cases, the dev lifecycle on a planted git root (`identical`, worktree removed, main checkout unchanged, no branch added) and a bad commit (`cleanroom_failed` at worktree_add); see it fail
- [X] T009 [US2] Implement the clean-room lifecycle in scripts/experiments/evidence.py: run id, main checkout state before/after, `git worktree add --detach`, `run-all` from the worktree's own evidence.py into out/cleanroom/<id>/run, compare, `git worktree remove --force` and `git worktree prune` in `finally`, `cleanroom_failed` with `failed_step`
- [X] T010 [US2] Make T008 pass

## Phase 5: User Story 3 - The real clean-room rebuild (P2)

**Goal**: build step for the registered mode (exercised by E26).

- [X] T011 [US3] Implement configure/build in scripts/experiments/evidence.py: build preset from the evidence build record (else windows-msvc-release), configure preset from the worktree's CMakePresets.json, targets from the record's `clis` (else midigenesis, midigenesis_studio_core), `cmd /c start /belownormal /wait /b cmake --build ... -j 8`, copy the Release folder to out/cleanroom/<id>/bin/release and pass `--bin-root`
- [ ] T012 [US3] Open task (divergence, after MG-769): the real clean-room run on the evidence commit against the bundle of record, run by E26 (MG-825)
  Note (from C:/GIT/MidiGenesis-tmp/closeout/reads-nightB1.md, sha256 3330585a8f, block 1, read at cd0451833d; box left open for a re-read): T012 is MG-3895 (lead decision of 2026-12-22); not done here.

## Phase 6: Polish

- [X] T013 Document the command in the evidence.py docstring and scripts/experiments/README.md
- [X] T014 Regenerate pins (`cmake -DREASON=... -DCLASS=pins -P cmake/goldens_update.cmake`) in tests/fixtures/pins-manifest.json
- [X] T015 Re-run `cmake --preset windows-msvc-ninja`, test-count check `ctest --preset agent-ninja-release -N -R "^(governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)"` (Total Tests: 2), run the named tests through the build token
- [X] T016 Write evidence under .autonomy/evidence/MG-795/ (command, exit code, log sha256, revision); checklist count 0

## Dependencies

T001-T003 before US1; US1 (comparator) before US2 (lifecycle uses it); US3 extends US2; Polish last.

## Parallel examples

T004 and T008 touch different files and can be written together; T005/T009/T011 share evidence.py and run in order.

## Implementation strategy

MVP = US1 (comparator). Then the dev lifecycle (US2), then the registered build step (US3), whose run of record waits
for MG-769.

## Phase 7: Convergence

- [X] T017 Register governance.r6_cleanroom_compare and governance.r6_cleanroom_planted_diff again in tests/r6/experiments.cmake (removed by Phase 2 D3, cf1b87619f; C++ programs tests/r6/pipeline/cleanroom/cleanroom_{compare,planted_diff}.cpp), list both in MG_GATE_RUN_CHECKS of tests/gate_scope.cmake, and run them through the test token per SC-004 (missing). 2026-12-22 slot 1: both pass (agent-ninja-release, 56 s planted_diff), with the three bundle tests.
