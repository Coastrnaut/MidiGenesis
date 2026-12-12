# Tasks: One labelled history area (MG-1195)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/move-and-reader-rules.md](contracts/move-and-reader-rules.md), [quickstart.md](quickstart.md)

Evidence folder: `specs/1195-mg-1195-one-labelled-history-area/evidence/` (called `evidence/` below). Prune
`out/r6-holdout` and every holdout path before any search; never search from the repository root without that prune.
Never edit `specs/` (other than this folder) or `.autonomy/`. Builds and tests run through the build and test tokens.

## Phase 1: Setup (before evidence)

- [ ] T001 Write `evidence/validate-before.txt`, `evidence/evidence-before/` and `evidence/owner-review-before/` (`mg_ledger validate`, `evidence` and `owner-review --write` into a temporary folder, never over committed pages) and `evidence/tests-before.txt` (sorted `ctest -N` names)
- [ ] T002 Write `evidence/move-table.tsv` (columns `old_path decision new_path reason blob sha256`; decisions `move`, `stay`; reasons `registration`, `frozen-json`, `hash-pinned`, `run-of-record`, `paper-pin`, `pinned-shell`, `-`): one row per tracked file under `docs/lab/engineering/rounds/`; `stay` (FR-002, research ruling §165 a) for each of repath.cpp's 23 registration paths found there (`registration`), every file `scripts/experiments/frozen.json` names (`frozen-json`), every file whose path and sha256 or blob hash appear together on one line or in one JSON object of a manifest, frozen, preregistration or ledger-evidence record (`hash-pinned`), every run-of-record input or output including experiment manifests and out-repo indexes (`run-of-record`), every paper pin record (`paper-pin`), and the 4 gate-pinned closeout and report shells whose fill is not committed (`pinned-shell`); a file the rule cannot decide stays; every other row `move` to `docs/lab/engineering/history/<path below rounds/>`
- [ ] T003 Write `evidence/readers.tsv` (columns `reader_path line old_path new_path kind`; kinds `code`, `test`, `script`, `build`, `living-doc`, `frozen-citation`) by searching every tracked file for each `move` row's old path; rows under `specs/`, `.autonomy/` or the moved files themselves are `frozen-citation`
- [ ] T004 Write `evidence/research-readers.tsv` (same columns) for the engineering files in `tests/`, `tools/`, `scripts/`, `cmake/` that name `docs/lab/round*` research paths (about 64); no edit now

## Phase 2: Foundational (check and readers first, research ruling §165 c, d)

- [ ] T005 Extend the dangling-reader check in `tools/repo_check/` so a missing path cited inside `specs/`, `.autonomy/` or `docs/lab/engineering/history/` is looked up in `docs/lab/history-words/engineering-path-map.tsv` (and research's path map when present) and counts as resolved when it maps to an existing file
- [ ] T005a Create `docs/lab/history-words/engineering-history-map.tsv` with its header only (`old_path new_path sha256_before sha256_after feature`), and make every path-resolving reader read it together with `engineering-path-map.tsv`: `mg_ledger premerge` and the frozen-spec check in `tools/ledger/`, the docs tests, and each other tool marked as a path resolver in `evidence/readers.tsv` (FR-014)
- [ ] T005b Register `governance.history_path_map` in `tests/governance/CMakeLists.txt` (FR-013): check each map row (old path absent, new path present, `sha256_before` = `sha256_after` = sha256 at the new path) and that every path cited in `specs/`, `.autonomy/`, `docs/lab/paper/ledger.json`, the history folder and every tracked `docs/lab` file whose name contains `deviation`, `rulings` or `closeout` resolves directly or through the maps to a file matching any hash the record states; holdout paths pruned; plus a fixture test under `tests/governance/fixtures/history_path_map/` that passes only when the check fails on one planted unresolved citation and one planted unequal-hash map row
- [ ] T005c Commit T005-T006 and T005a-T005b as the reader-first commit, before any `git mv` (FR-014, SC-007); targeted tests through the test token pass with the empty map
- [ ] T006 Register `governance.history_dangling_reader_planted` in `tests/governance/CMakeLists.txt` with a fixture tree under `tests/governance/fixtures/history_dangling/` holding one live reader of a missing `docs/lab` path; the test passes only when the check fails and names that reader; it also holds one frozen citation that resolves through a fixture path map and must not be reported

## Phase 3: User Story 1 - one labelled history folder (P1)

**Independent test**: each `move` row's blob equals the blob at its new path; registration list unchanged.

- [ ] T007 [US1] Write `docs/lab/engineering/history/README.md` with one section per subfolder (`archive`, `round2` to `round8`, `post-experiments-sweep.md`): dates, what it holds, why it is kept; and `docs/lab/engineering/rounds/README.md` listing every `stay` row with its reason and pointing to the history folder
- [ ] T008 [US1] Move every `move` row with `git mv` to its `new_path`, append one `old_path new_path sha256_before sha256_after MG-1195` row per move to `docs/lab/history-words/engineering-history-map.tsv` (before equal to after, FR-004); never move a research/paper file or a `stay` row (FR-015), and stage it together with T009 (one commit, FR-011)

## Phase 4: User Story 2 - every live reader resolves (P1)

**Independent test**: dangling-reader check 0; planted test passes; validate and reports identical.

- [ ] T009 [US2] Repoint every non-`frozen-citation` row of `evidence/readers.tsv` (old path text replaced by new path text, nothing else on the line changed), including `tools/ledger/ledger.cpp` (archive plans, Round 6 id map, Round 8 plan) and the dated-plan list in `tools/ledger/bind.cpp`; commit together with T008
- [ ] T010 [US2] Build Release; write the after captures of validate, evidence and owner-review (equal to before); confirm no code reader names a moved old path (SC-007); run through the test token `ctest -R "^(governance|docs)\.|^ledger_cpp\.|^evidence\.|^repo_check\."` and every test of a touched tests/ folder; all pass

## Phase 5: User Story 3 - frozen citations verifiable (P2)

**Independent test**: every frozen citation resolves through the path map to the same blob.

- [ ] T011 [US3] For every citation in the FR-013 frozen and gated records, resolve it directly or through the maps and compare its sha256 with any hash the record states and with the base commit's bytes at the old path; write `evidence/frozen-citations.tsv` (0 `unresolved`, 0 `hash-mismatch`); `governance.history_path_map` passes

## Phase 6: Research coupling (later gated changes)

- [ ] T012 For each research rename batch (RP-234 first, then RP-237 waves), repoint the matching `evidence/research-readers.tsv` rows from research's rename table in the same candidate branch as the research rename, so one batch gate records both; leave rows whose research rename has not landed unchanged

## Phase 7: Polish

- [ ] T013 Run `mg_ledger registration-unchanged --base <before commit>`; write `evidence/tests-after.txt` (equal to before plus `governance.history_dangling_reader_planted`, `governance.history_path_map` and its fixture test); confirm the reader-first commit precedes the move commit and no holdout path was walked (FR-010, SC-007); confirm `git diff --stat <before>` shows nothing under other `specs/` folders or `.autonomy/`; run quickstart.md steps 1-5

## Dependencies

T001-T004 before any edit. T005, T005a, T005b, T006 then T005c before the move (check and readers first), and committed on their own so they can land before RP-223's first wave. T007-T009 one commit. T010-T011 after. T012 only
with research renames. T013 last.

## Implementation strategy

MVP: US1 and US2 in one commit (moves, path map, repoints) after the check and planted test. US3 is a verification.
Research coupling follows research's schedule.
