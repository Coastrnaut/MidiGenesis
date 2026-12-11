# Tasks: Feature lifecycle and specs/ folder deletion (MG-1086)

**Input**: Design documents from `specs/1086-mg-1086-feature-lifecycle-specs-folder-deletion/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/cli.md

**Tests**: required by the spec (SC-001..SC-004 name CTest drivers).

**Owner rule (every task)**: never delete, move or edit a real `specs/` folder or real record; no authorization
record is added to this repository; drivers work only in disposable repositories under the build tree, except the
read-only real-tree refusal case.

## Phase 1: Setup

- [X] T001 Add `spec_lifecycle.cpp` to mg_ledger_lib in tools/ledger/CMakeLists.txt and dispatch `spec-lifecycle` to `cmdSpecLifecycle` in tools/ledger/main.cpp (usage line added to the header comment; no other command reaches the lifecycle code, FR-010)
- [X] T002 Create tools/ledger/spec_lifecycle.h with the command contract of contracts/cli.md (exit 0/1/2/3) and `int cmdSpecLifecycle(const Paths&, const std::vector<std::string>&)`

## Phase 2: Foundational

- [X] T003 In tools/ledger/spec_lifecycle.cpp implement the shared pieces: protocol-disabled Git wrapper, option parser (repeatable `--feature`), citation loading through `parseSpecCitations`, per-citation verification at HEAD (commit present, `merge-base --is-ancestor`, blob present, SHA-256 equal), working-tree file listing of a folder (`git ls-files` + untracked/modified via `git status --porcelain --untracked-files=all -- <folder>`)
- [X] T004 In tools/ledger/spec_lifecycle.cpp implement plan file format and parser for `mg.r8.spec_deletion_plan/1` ("head 40-hex", "features sorted unique", "files {id, path, sha256}; path starts with the feature's cited folder + `/`, is under `specs/`, has no `..`; sorted by path; non-empty"); malformed → exit 2
- [X] T005 Create tests/ledger_cpp/spec_lifecycle/common.cmake: includes ../spec_history/common.cmake, adds `_sl_run` (runs `mg_ledger --root <repo> spec-lifecycle ...`, sets rc/out, optional unchanged-state check), a Spec Kit folder writer and an authorization record writer

## Phase 3: User Story 1 - Feature lifecycle through an ordinary merge (P1)

**Goal/Independent test**: `governance.r8_spec_lifecycle_merge` (SC-001, R8F02-AC04).

- [X] T006 [US1] Implement `status` in tools/ledger/spec_lifecycle.cpp: per ledger feature with a spec_path print `<state> <id> <path>` (active/cited/retired/blocked per data-model.md; a present folder whose file set or bytes differ from its citation is active) and `spec lifecycle: <a> active, <c> cited, <r> retired, <b> blocked`; exit 1 when b > 0; read-only
- [X] T007 [US1] Write tests/ledger_cpp/spec_lifecycle/merge.cmake: feature branch with spec, plan, tasks, checklist, amendment and an evidence file; map + status (cited); removal commit; `--no-ff` merge into integration; verify OK, status `0 active, 0 cited, 1 retired, 0 blocked`, `ls-tree` lacks the folder, evidence present; delete branch ref; is-ancestor exit 0 and identical counts; squash variant → status blocked, exit 1; drift variant (edited file in place) → active; shallow variant (depth-1 clone of the merged repository through file://, made by the driver) → status blocked, exit 1, never retired
- [X] T008 [US1] Register `governance.r8_spec_lifecycle_merge` in tests/ledger_cpp/CMakeLists.txt (labels governance;ledger_cpp, PASS_REGULAR_EXPRESSION `merge.cmake: all [0-9]+ cases ok`)

## Phase 4: User Story 2 - Staged physical deletion with dry run (P1)

**Goal/Independent test**: `governance.r8_spec_lifecycle_delete` (SC-002, R8F02-AC06).

- [X] T009 [US2] Implement `plan` in tools/ledger/spec_lifecycle.cpp: eligibility per FR-002, block codes SPEC_NOT_ELIGIBLE, SPEC_UNKNOWN, SPEC_DRIFT, SPEC_DIRTY, SPEC_READER (`git grep -l -F <folder> HEAD` excluding `specs/`, `.autonomy/ledger.json` and the given citation file); writes the plan only when nothing blocks; prints `stage <path>` lines and the summary
- [X] T010 [US2] Implement `dry-run` in tools/ledger/spec_lifecycle.cpp: SPEC_PLAN_STALE when HEAD differs; one `git rm --dry-run --` call with the exact path list, compare output set with plan set, SPEC_DIFF extra/missing; never writes
- [X] T011 [US2] Implement `apply --plan FILE --citations FILE --authorization FILE` in tools/ledger/spec_lifecycle.cpp: authorization first (FR-005, exit 3), re-check plan blocks and dry-run at HEAD (exit 1, no write), `git rm -q --` once per file, verify `git diff --cached --name-status` equals the plan with all `D` else SPEC_STAGED_MISMATCH exit 1; never commits, moves refs or pushes
- [X] T012 [US2] Write tests/ledger_cpp/spec_lifecycle/delete.cmake: repo with two cited features, product/config/tool files; plan (staged list), dry-run (identical, state unchanged), committed authorization, apply (staged name-status == plan, all D, `git status --porcelain` no other path, product files unchanged); block cases: unknown extra file, drift, dirty, reader in tools/, uncited feature, stale plan, hand-edited plan path outside specs/ (exit 2)
- [X] T013 [US2] Register `governance.r8_spec_lifecycle_delete` in tests/ledger_cpp/CMakeLists.txt

## Phase 5: User Story 3 - Deletion refused without authorization (P1)

**Goal/Independent test**: `governance.r8_spec_lifecycle_refusal` (SC-003, owner rule).

- [X] T014 [US3] Write tests/ledger_cpp/spec_lifecycle/refusal.cmake: disposable repo with a valid plan; apply without `--authorization`, with an untracked record, a locally modified record, a record outside the repo, a wrong plan_sha256, wrong features, missing field and wrong schema → each exit 3 `SPEC_DELETE_UNAUTHORIZED`, state unchanged (refs, HEAD, index digest, status); real tree case: `--root SOURCE_ROOT` with a plan naming `specs/0000-mg-0000-never-exists/spec.md` and an authorization path outside the repo → exit 3, real refs/HEAD/`status --porcelain -- specs .autonomy`/index digest unchanged
- [X] T015 [US3] Register `governance.r8_spec_lifecycle_refusal` in tests/ledger_cpp/CMakeLists.txt with `-DSOURCE_ROOT=${PROJECT_SOURCE_DIR}`

## Phase 6: Polish & Cross-Cutting

- [X] T016 Declare tools/ledger/spec_lifecycle.cpp (historical) and tests/ledger_cpp/spec_lifecycle/*.cmake (fixture) in tests/governance/r8/spec_readers.json (FR-009)
- [X] T017 Build mg_ledger through the build token; run `^governance\.r8_spec_(lifecycle|history)_` and `^(governance|docs)\.` through the test token; record results in tasks.md notes
- [X] T018 SC-004 check: `git diff --stat <base>..HEAD -- specs` lists only this group's own new spec folders; no authorization record in the repository

## Dependencies

T001-T005 before stories; US1 (T006-T008) before US2 (plan reuses status classification); US3 (T014-T015) after T011.
T016 any time after T009. T017-T018 last.

## Parallel opportunities

T005 with T003/T004 (different files); T007, T012, T014 drivers can be written in parallel once the contract is fixed.

## Implementation strategy

MVP: US1 (status + lifecycle proof). Then US2 and US3 together (apply is only safe with its refusal tests).

## Results (2026-12-10, slot-2 Ninja Release, build/test tokens)

- `governance.r8_spec_lifecycle_merge` (43 cases), `_delete` (72 cases), `_refusal` (60 cases incl. the real-tree
  refusal) pass; `governance.r8_spec_history_*` pass; `governance.r6_pin_manifest` passes with the refusal driver's
  planted all-zero digest classed as input; `governance.r6_test_honesty` passes with entry r8-g19-drivers.
- `^(governance|docs)\.`: only the known integ failures remain (r6_evidence_build_record, r8_dispositions,
  r8_spec_readers with the pre-existing read_trace.cpp/SKILL.md problems, r8_loc_census).
  `governance.ledger_extend_negative` failed once under load (record/17 ledger diff hash) and passed on rerun without
  any change: reported as a possible flake, not caused by this feature (no ledger write path changed).
- SC-004 / T018: the group diff after the predecessor merges touches only the two new spec folders, tools/ledger
  (spec_lifecycle sources, dispatch), tools/repo_check/checks/retirement.cpp and tests; no real specs/ folder, no
  .autonomy file, no authorization record.
- Converge: no remaining gap.
