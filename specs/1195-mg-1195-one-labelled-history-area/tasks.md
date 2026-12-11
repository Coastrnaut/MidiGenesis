# Tasks: One labelled history area (MG-1195)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/move-and-reader-rules.md](contracts/move-and-reader-rules.md), [quickstart.md](quickstart.md)

Evidence folder: `specs/1195-mg-1195-one-labelled-history-area/evidence/` (called `evidence/` below). Prune
`out/r6-holdout` and every holdout path before any search; never search from the repository root without that prune.
Never edit `specs/` (other than this folder) or `.autonomy/`. Builds and tests run through the build and test tokens.

## Phase 1: Setup (before evidence)

- [ ] T001 Write `evidence/validate-before.txt`, `evidence/evidence-before/` and `evidence/owner-review-before/` (`mg_ledger validate`, `evidence` and `owner-review --write` into a temporary folder, never over committed pages) and `evidence/tests-before.txt` (sorted `ctest -N` names)
- [ ] T002 Write `evidence/move-table.tsv` (columns `old_path decision new_path reason blob`; decisions `move`, `stay`; reasons `registration`, `hash-pinned`, `-`): one row per tracked file under `docs/lab/engineering/rounds/`; `stay` for `rounds/round6/claim-table-rules.md` (`registration`) and for every file whose path and sha256 or blob hash appear together on one line or in one JSON object of a committed file (`hash-pinned`); every other row `move` to `docs/lab/engineering/history/<path below rounds/>`
- [ ] T003 Write `evidence/readers.tsv` (columns `reader_path line old_path new_path kind`; kinds `code`, `test`, `script`, `build`, `living-doc`, `frozen-citation`) by searching every tracked file for each `move` row's old path; rows under `specs/`, `.autonomy/` or the moved files themselves are `frozen-citation`
- [ ] T004 Write `evidence/research-readers.tsv` (same columns) for the engineering files in `tests/`, `tools/`, `scripts/`, `cmake/` that name `docs/lab/round*` research paths (about 64); no edit now

## Phase 2: Foundational (check first)

- [ ] T005 Extend the dangling-reader check in `tools/repo_check/` so a missing path cited inside `specs/`, `.autonomy/` or `docs/lab/engineering/history/` is looked up in `docs/lab/history-words/engineering-path-map.tsv` (and research's path map when present) and counts as resolved when it maps to an existing file
- [ ] T006 Register `governance.history_dangling_reader_planted` in `tests/governance/CMakeLists.txt` with a fixture tree under `tests/governance/fixtures/history_dangling/` holding one live reader of a missing `docs/lab` path; the test passes only when the check fails and names that reader; it also holds one frozen citation that resolves through a fixture path map and must not be reported

## Phase 3: User Story 1 - one labelled history folder (P1)

**Independent test**: each `move` row's blob equals the blob at its new path; registration list unchanged.

- [ ] T007 [US1] Write `docs/lab/engineering/history/README.md` with one section per subfolder (`archive`, `round2` to `round8`, `post-experiments-sweep.md`): dates, what it holds, why it is kept; and `docs/lab/engineering/rounds/README.md` listing every `stay` row with its reason and pointing to the history folder
- [ ] T008 [US1] Move every `move` row with `git mv` to its `new_path`, append one `old_path new_path MG-1195` row per move to `docs/lab/history-words/engineering-path-map.tsv`, and stage it together with T009 (one commit, FR-011)

## Phase 4: User Story 2 - every live reader resolves (P1)

**Independent test**: dangling-reader check 0; planted test passes; validate and reports identical.

- [ ] T009 [US2] Repoint every non-`frozen-citation` row of `evidence/readers.tsv` (old path text replaced by new path text, nothing else on the line changed), including `tools/ledger/ledger.cpp` (archive plans, Round 6 id map, Round 8 plan) and the dated-plan list in `tools/ledger/bind.cpp`; commit together with T008
- [ ] T010 [US2] Build Release; write the after captures of validate, evidence and owner-review (equal to before); run through the test token `ctest -R "^(governance|docs)\.|^ledger_cpp\.|^evidence\.|^repo_check\."` and every test of a touched tests/ folder; all pass

## Phase 5: User Story 3 - frozen citations verifiable (P2)

**Independent test**: every frozen citation resolves through the path map to the same blob.

- [ ] T011 [US3] For every `frozen-citation` row, look the old path up in the path map and compare the blob at the base commit's old path with the blob at the new path; write `evidence/frozen-citations.tsv` (all equal)

## Phase 6: Research coupling (later gated changes)

- [ ] T012 For each research rename batch (RP-234 first, then RP-237 waves), repoint the matching `evidence/research-readers.tsv` rows from research's rename table in the same candidate branch as the research rename, so one batch gate records both; leave rows whose research rename has not landed unchanged

## Phase 7: Polish

- [ ] T013 Run `mg_ledger registration-unchanged --base <before commit>`; write `evidence/tests-after.txt` (equal to before plus `governance.history_dangling_reader_planted`); confirm `git diff --stat <before>` shows nothing under other `specs/` folders or `.autonomy/`; run quickstart.md steps 1-5

## Dependencies

T001-T004 before any edit. T005-T006 before the move (check first), and committed on their own so they can land before RP-223's first wave. T007-T009 one commit. T010-T011 after. T012 only
with research renames. T013 last.

## Implementation strategy

MVP: US1 and US2 in one commit (moves, path map, repoints) after the check and planted test. US3 is a verification.
Research coupling follows research's schedule.
