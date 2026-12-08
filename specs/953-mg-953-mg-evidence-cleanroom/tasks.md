---

description: "Task list for MG-953 mg_evidence cleanroom"
---

# Tasks: `mg_evidence cleanroom`: rebuild a commit in a detached worktree and compare (MG-953)

**Input**: Design documents from `specs/953-mg-953-mg-evidence-cleanroom/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cleanroom-cli.md, quickstart.md

**Implement gate (pipelined)**: implementation starts only after these are on main:
- MG-910 (bundle compare, `compareReport`, `cleanroomMd`, group G2);
- MG-950 with MG-951 and MG-952 (run-all, the entry runner and `atomic_write`, group OA).
MG-907 (refusals, equiv) and MG-908 are already on main. Before implement, `git merge main`.

**Tests**: requested by the spec (FR-014..FR-016, SC-001..SC-005). Development, synthetic and planted inputs only.
Never a registered-mode clean room on the repository, never out/r6-holdout, its backup or the sealed briefs (prune
out/r6-holdout before any find or grep under out/ or the repository root). Committed fixtures never hold holdout path
text; use `@HOLDOUT@`, replaced in a temporary copy.

## Phase 1: Setup

- [X] T001 Add cleanroom.cpp and cleanroom_commands.cpp to tools/evidence/CMakeLists.txt (mg_evidence_lib), register `cleanroom` in tools/evidence/commands.cpp, and keep the deferred mg_assert_qt_free(mg_evidence) guard (FR-013)
- [X] T002 [P] Add docs/cli/schema/evidence-cleanroom.schema.json for midigenesis.r6.cleanroom_report.v1 inside the mg.evidence.cli/1 envelope, with mode in {compare, dev, registered} and outcome in {identical, content_differs, invalid_bundle, cleanroom_failed} (FR-009)

## Phase 2: Foundational

- [X] T003 Implement in tools/evidence/cleanroom.h and tools/evidence/cleanroom.cpp: `relTo` (root-relative, else `<external>/<name>`), `checkoutState` (head, sorted branch refnames, sorted root-relative worktrees, porcelain status lines; empty git output kept as `""`), and `step` (append {name, exit_code}; -1 when the start fails or the timeout ends it) through the MG-906 process helper with MG-950's timed start, byte-equal to scripts/experiments/evidence.py:1346-1369 (FR-003, FR-008, FR-012)
- [X] T004 Implement option parsing and usage rules in tools/evidence/cleanroom_commands.cpp: `--reference`, `--candidate`, `--commit`, `--dev-bin`, `--report-dir`, `--root` (default the current directory), `--json`; exit 2 with evidence.py's text for the rules of evidence.py:1487-1489; MG-907 `refusedPath` and MG-908 secret-like refusal on every path option before any process starts (FR-001, FR-010, FR-014)

## Phase 3: User Story 1 - clean room of a commit (P1)

**Goal**: the commit-mode report equals evidence.py's. **Independent test**: the development clean room on the
MG-795 planted git root, old vs new.

- [X] T005 [US1] Implement `cleanroomBuild` in tools/evidence/cleanroom.cpp: record read through MG-916 (absent means `{}`), `configurations.release.preset` default `windows-msvc-release`, `clis` default `midigenesis midigenesis_studio_core`, plus `mg_evidence`; the build-preset lookup exactly as evidence.py:1378-1384 (finding F1 kept, FR-004a) with step configure exit 5 when absent; `cmake --preset <configure>` in src; the build through `cmd /c start /belownormal /wait /b cmake --build --preset P -j 8 --target ...` on Windows and `nice -n 10 cmake --build ...` on Linux; build_output exit 3 when no `<first target>.exe` under a Release folder; copy that folder to `<run>/bin/release`, and copy the built mg_evidence executable to `<run>/driver/` (missing: step build_output exit 3) (FR-004, FR-005, FR-011)
- [X] T006 [US1] Check research R2 before relying on it: under the Windows wrapper a planted failing command (`cmake -P <missing file>`) gives a non-zero step exit; record the result in specs/953-mg-953-mg-evidence-cleanroom/equivalence.md (FR-004)
- [X] T007 [US1] Implement `cleanroom` in tools/evidence/cleanroom.cpp: reference missing exit 3; rev-parse; run id `cleanroom-<UTC yyyymmddThhmmssZ>-<sha10|nocommit>` with the `-n` suffix; doc {mode, commit, worktree, steps}; before state; worktree_add (600 s) or step worktree_add exit 2 when the sha is empty; bins from `--dev-bin` or the build; run_all as `<driver> run-all --root <run>/src --out <run>/run <bins>` (driver: the built `<run>/driver/mg_evidence` in registered mode, `programDir()/mg_evidence` in dev mode; 7200 s); bundle exit 3 when no bundle.zip; MG-910 `compareReport` then step compare 0; the outcome rule of evidence.py:1447-1450 (FR-003, FR-005, FR-006, FR-008)
- [X] T008 [US1] Implement the removal scope guard in tools/evidence/cleanroom.cpp in evidence.py:1435-1446 order: worktree_remove (600 s, only when src exists), prune, recursive delete and second prune when src is still there, `worktree_removed`, empty run-folder removal, after state and `unchanged`; it also runs on an internal error, which then exits 3 `error: cleanroom internal: <what>` with no report (FR-007, FR-012)
- [X] T009 [US1] Write the report in tools/evidence/cleanroom_commands.cpp: the default keys of evidence.py:1500-1501, pretty `ensure_ascii=False` JSON with a final newline and MG-910 `cleanroomMd`, both through MG-950's `atomic_write` into `--report-dir` or `<run>-report`; stdout the same document (the envelope with `--json`); a write failure exits 3 `error: cannot write <name>` (FR-009, FR-012)
- [X] T010 [US1] Add a `--tool python|evidence` switch (default python) and an `--evidence EXE` argument to tests/r6/pipeline/cleanroom/cleanroom_common.py; make test_cleanroom_planted_diff.py run its lifecycle and planted cases once per tool and print its existing OK line only when both passes are ok (FR-016, SC-002, SC-003)
- [X] T011 [US1] Write tests/evidence/cleanroom/cleanroom.cmake (evidence.r7_cleanroom): on the MG-795 planted git root (built in the test's work folder through the Python plant, E81, development binaries) run both tools' development clean rooms with `--report-dir`, compare the reports with `mg_evidence equiv compare` declaring only the `worktree` timestamp segment volatile; then the five planted failures of SC-003 (missing commit; a reference with one planted content byte; a run-all failure from a planted broken entry; on a synthetic registered root with a CMakePresets.json lacking `windows-msvc-release` and no record, and with a synthetic record whose preset is `windows-msvc`, each stopping at step configure exit 5 before any build), each old vs new; log the compare-mode and clean-room durations (informational); `git worktree list` before equals after for every case (SC-004); one planted failing verdict (an altered report byte the comparator must call different); print FAIL lines and `r7_cleanroom: OK` only on a full pass (FR-015, SC-002, SC-003, SC-004)

## Phase 4: User Story 2 - compare mode (P1)

**Goal**: `cleanroom --reference A --candidate B` gives evidence.py's compare report. **Independent test**: the O7 pairs.

- [X] T012 [US2] Implement compare mode in tools/evidence/cleanroom_commands.cpp: both bundles present (else exit 3 `bundle <name> missing`), MG-910 `compareReport` plus mode compare, commit null, steps [], worktree null, worktree_removed null, main_checkout null, report folder `<root>/out/cleanroom/compare-report` by default (FR-002)
- [X] T013 [US2] Make tests/r6/pipeline/cleanroom/test_cleanroom_compare.py run its pairs once per tool through the T010 switch, comparing the report summaries with compare-golden.json and the two tools' report files byte for byte (FR-016, SC-001)
- [X] T014 [US2] Add the O7 pairs (identical, one content byte, volatile only) and the invalid pair to tests/evidence/cleanroom/cleanroom.cmake, built from tests/r6/pipeline/bundle/fixture-run in the work folder, compared old vs new byte for byte (SC-001)
- [X] T015 [US2] Register evidence.r7_cleanroom in tests/evidence/CMakeLists.txt inside `if(Python3_EXECUTABLE AND TARGET mg_evidence AND TARGET midigenesis_ws AND TARGET midigenesis_studio_core AND TARGET midigenesis)` with LABELS evidence, TIMEOUT 900, ENVIRONMENT QT_QPA_PLATFORM=offscreen, PASS_REGULAR_EXPRESSION "r7_cleanroom: OK" and FAIL_REGULAR_EXPRESSION "FAIL "; pass `--evidence $<TARGET_FILE:mg_evidence>` to governance.r6_cleanroom_compare and governance.r6_cleanroom_planted_diff in tests/r6/experiments.cmake only under the same targets, keeping names, labels, timeouts and pass expressions (FR-015, FR-016, SC-005)

## Phase 5: User Story 3 - equivalence record (P2)

- [X] T016 [US3] Write specs/953-mg-953-mg-evidence-cleanroom/equivalence.md: inputs and classes (S: fixture run folder; P: planted pairs, planted git root, synthetic registered roots), per-field verdicts from `mg_evidence equiv`, the planted cases with both tools' verdicts, the condition 10 list of every old silent default (plan census) as required or optional, the condition 5 raise map, and finding F1 (FR-011, FR-012, FR-014)
- [X] T017 [US3] Add the path-map rows to docs/lab/round6/experiments-path-map.md (evidence.py cleanroom, cleanroom_build, checkout_state, step, cleanroom_main to `mg_evidence cleanroom`, with commit and test names), declare the volatile `worktree` timestamp and the code-identity changes (driver inside the clean room, `mg_evidence` added to the build list) before merge, and add the clean-room part of docs/lab/engineering/rounds/round7/equivalence/orchestration.md (FR-014)

## Phase 6: Polish

- [X] T018 Confirm frozen.json, the files it pins, the deviation-log registration rows and scripts/experiments/evidence.py are byte-unchanged (`git diff --stat main -- <paths>` empty); run the governance tooling_portable, test_honesty and qt_free checks; build and run `ctest -R "^(evidence\.r7_cleanroom|governance\.r6_cleanroom_compare|governance\.r6_cleanroom_planted_diff)$"` through the build token, below-normal priority, -j 8; then tick the tasks (FR-016, SC-005)

## Dependencies

- T001-T004 come before every story. US2 (T012-T014) needs only T001-T004 and MG-910, so it can land first; US1
  (T005-T011) needs MG-950. T015 needs T011 and T014. US3 needs US1 and US2.
- [P]: T002 alongside T003/T004; T012-T014 alongside T005-T009.

## Implementation Strategy

MVP: US2 compare mode (the existing CTests' command line), then US1's development clean room and planted failures,
then the equivalence record. One commit per logical unit, with the WIP committed after each task.

## Implementation notes (MG-953 implement, lead-reversible decisions)

- T001/T003/T004/T009/T012: one file, tools/evidence/cleanroom.cpp, holds the port and the command (no cleanroom.h or
  cleanroom_commands.cpp: nothing else includes them). The timed child start (`runTimed`, `onPath`) went to
  tools/evidence/proc.cpp for MG-954/955 reuse; run-all and the prereg runner keep their own poller calls (no
  refactor in this group).
- T004: `--root` is not refusal-checked (the repository itself holds tests/fixtures/r6/main, so the folder rule refused
  every run); every other path option is.
- T003: `branches` comes from `git show-ref --heads` (same refnames; the process helper refuses `%` on Windows).
- T011/T014: the cases run end to end through both tools in tests/r6/r7/cleanroom_check.py (evidence.r7_cleanroom)
  instead of a cleanroom.cmake script, so evidence.py itself is the oracle; commit-mode environment differences are
  declared (equivalence.md) and blanked there.
- T006: checked by hand on the slot (the wrapper with `cmake -P <missing file>` gives exit 1); recorded in
  equivalence.md.
