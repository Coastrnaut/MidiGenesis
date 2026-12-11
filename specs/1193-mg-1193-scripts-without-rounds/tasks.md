# Tasks: scripts/ without rounds (MG-1193)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/comment-only-change.md](contracts/comment-only-change.md), [quickstart.md](quickstart.md)

Evidence folder: `specs/1193-mg-1193-scripts-without-rounds/evidence/` (called `evidence/` below). Never read, list or
run anything under `out/r6-holdout` or another holdout path; prune them before any folder walk. Builds and tests run
through the build and test tokens at below-normal priority.

## Phase 1: Setup (before evidence)

- [ ] T001 Write `evidence/tests-before.txt` (sorted test names from `ctest --preset windows-msvc-release -N`) and the list of tests that run a script under `scripts/` (tests whose CMake file names `scripts/experiments`, plus `governance.r6_*` and `governance.r7_*`) into `evidence/script-tests.txt`
- [ ] T002 Run the tests of `evidence/script-tests.txt` and every entry script's `--help` before any edit; write `evidence/outputs-before.tsv` (columns `test_or_script output sha256`)

## Phase 2: Foundational (pins)

- [ ] T003 Write `evidence/pins.tsv` (columns `path kind found_in`; kinds `hash-pinned`, `registration`, `persisted`): `scripts/experiments/theory_reference/*` `hash-pinned`, `frozen.json` and `multiplicity_registry.json` `registration`, the other seven JSON files `persisted`; then, for every other file under `scripts/`, search its git blob hash, its sha256 and its path followed by a hash in committed files outside `scripts/` (holdout paths pruned) and in the results checkout's run manifests when present (absence written as a row); each hit becomes `hash-pinned`

## Phase 3: User Story 1 - readable scripts, same outputs (P1)

**Independent test**: `parsed-code.tsv` all `yes`; outputs equal.

- [ ] T004 [P] [US1] Reword comments, docstrings and person-only help in the shared files `scripts/experiments/*.py` not in `evidence/pins.tsv`, by MG-1189's comment rules and research R2 (round history dropped, plan id dropped beside an MG id, kept alone as `plan-id`; output strings, dated paths, test names, fixture paths, run folders and tested help text kept)
- [ ] T005 [P] [US1] Same rewording in the entry folders `scripts/experiments/e*/` not in `evidence/pins.tsv`
- [ ] T006 [P] [US1] Same rewording in `scripts/README.md`
- [ ] T007 [US1] Write `evidence/parsed-code.tsv` (columns `path equal`): each changed `.py` file parsed with `python -I` before and after, docstrings removed, trees compared; any `no` row is reverted and redone
- [ ] T008 [US1] Write `evidence/kept-lines.tsv` (columns `path line reason owner`; reasons `hash-pinned`, `registration`, `persisted`, `dated-path`, `test-name`, `fixture-path`, `plan-id`, `other-meaning`; owners `MG-1165`, `MG-1187`, `MG-1195` or `-`) from `mg_repo_check round-wording --inventory` for `scripts/`

## Phase 4: User Story 2 - pinned and registered files untouched (P1)

**Independent test**: blob hashes of `pins.tsv` files equal; registration list equal.

- [ ] T009 [US2] Compare the blob hash of every `evidence/pins.tsv` file at the base and at the branch tip (all equal) and run `mg_ledger registration-unchanged --base <before commit>`; write both results to `evidence/pins-check.txt`

## Phase 5: Polish

- [ ] T010 Run the tests of `evidence/script-tests.txt` and the `--help` captures again through the test token; write `evidence/outputs-after.tsv` and compare with `outputs-before.tsv` (equal); run `^(governance|docs)\.`
- [ ] T011 Write `evidence/tests-after.txt` (equal to `tests-before.txt`); lower the `scripts/` rows with `mg_repo_check round-wording --lower-ratchet` in `docs/lab/history-words/engineering-ratchet.tsv`; check live lines equal kept-lines rows not marked `other-meaning`; run quickstart.md steps 1-5

## Dependencies

T001-T003 before any edit. T004-T006 in parallel, then T007-T008. T009 after US1. T010-T011 last.

## Implementation strategy

One commit for the pins and before evidence, one for the rewording with its proof, one for the after evidence and
ratchet.
