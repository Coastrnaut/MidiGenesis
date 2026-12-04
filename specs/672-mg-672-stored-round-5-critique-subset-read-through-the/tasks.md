# Tasks: Stored Round 5 critique subset read through the R6-220 corpus loader (MG-672, R6-160)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/stored-subset.md, quickstart.md
**Tests**: required (preamble S5); named test `governance.r6_critique_stored_corpus`, written first and shown failing.
**Kind**: research-only (no native build; configure only after registering the ctest).

## Phase 1: Setup

- [X] T001 Create the directory tests/r6/critique/stored/ and register `governance.r6_critique_stored_corpus` (`python -I`, LABELS governance, PASS_REGULAR_EXPRESSION "critique stored corpus: OK", TIMEOUT 300) in tests/governance/CMakeLists.txt beside the MG-664 tests

## Phase 2: Foundational (test first)

- [X] T002 Write tests/r6/critique/stored/test_critique_stored_corpus.py covering every acceptance scenario (US1-1 regeneration equals committed manifest and per-item fields; US1-2 n_items equals len(items) with a non-empty small_n_note; US1-3 cited ids in facts or in unmatched_fact_ids; US2-1/US2-2 every MG-642 stage record and census source selected or in not_selected with a non-empty reason; US3-1 empty facts, US3-2 missing and wrong source_sha256, US3-3 unknown record id each fail on a deep copy naming the item; US3-4 AST network scan of stored_subset.py with a planted `import urllib.request` copy failing; single-reader rule `single_reader_violations` empty; no request id, reply or prompt field in the manifest; FR-010 no hand label field such as `support`, `supported`, `faithful`, `verdict` or `quality` on any item); print "critique stored corpus: OK"
- [X] T003 Run the test before any builder or manifest exists and keep the failing output as .autonomy/evidence/MG-672/red.log

## Phase 3: User Story 1 - Frozen, provenance-recorded subset (P1)

**Goal**: the manifest lists every S5a finding and S5b change with facts, census row, hashes and label.
**Independent test**: `python -I tests/r6/critique/stored/stored_subset.py check` exits 0.

- [X] T004 [US1] Implement `build(corpus)` in tests/r6/critique/stored/stored_subset.py: select loader stage records S5a (`critique`, pointer `/text#/findings/<i>`) and S5b (`critic_diff`, pointer `/changes/<i>`) graded bindable; facts from the same campaign's S4 record as `{id, text, flagged}` with ids F1..Fn in S4 order ("facts: non-empty list"); source and fact hashes from `Corpus.files`; item_sha256 = sha256 of canonical JSON ("sorted keys, `,`/`:` separators, UTF-8"); label/provider/model from the loader record; stage_title from the run's preflight metadata file handed out by the loader; header fields per data-model.md (`provider_calls` 0, `usd` 0, census_sha256_lf of the committed census)
- [X] T005 [US1] Implement `item_object(item, corpus)` (hash-verified read of the pointed object) and the `write`/`check` CLI (exit 0/1/2 per contracts/stored-subset.md) in tests/r6/critique/stored/stored_subset.py
- [X] T006 [US1] Generate tests/r6/critique/stored/manifest.json with `stored_subset.py write` (LF, sorted keys) and confirm n_items = 6 from 2 critique texts

## Phase 4: User Story 2 - Not-selected rows (P2)

**Goal**: every other MG-642 stage record and every other census source is listed with its reason.
**Independent test**: the coverage check in the named test passes.

- [X] T007 [US2] Add the not-selected tables (stage reasons for S0, S1, S1.5, S1.turn1.refused, S2, S3, S4, S6, S7a, S7b, S8, AB; source reasons per census kind incl. MG-375 result files) to `build` in tests/r6/critique/stored/stored_subset.py and regenerate manifest.json

## Phase 5: User Story 3 - Detectable failure (P1)

**Goal**: `validate(manifest, corpus)` reports every planted failure.
**Independent test**: the negative self-tests in the named test pass.

- [X] T008 [US3] Implement `validate(manifest, corpus)` in tests/r6/critique/stored/stored_subset.py (empty facts, missing/wrong source or item hash, record not yielded by the loader, source not in the census, n mismatch, census hash, coverage) and call it from `check`

## Phase 6: Polish and evidence

- [X] T009 [P] Write tests/r6/critique/stored/README.md (what the subset is, n = 6 and why small n is reported as is, how E48 reads an item via `item_object`, no copied reply text, regeneration command)
- [ ] T010 Configure only: `cmake --preset windows-msvc` at below-normal priority; test-count check `ctest --preset windows-msvc-release -N -R "^(governance\.r6_critique_stored_corpus)"` gives Total Tests: 1 (count-check.log)
- [ ] T011 Run the named test (`R6RX='^^(governance\.r6_critique_stored_corpus)'`, named-test.log) and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` (governance-docs.log); list binary-dependent failures of the configure-only tree
- [ ] T012 Write .autonomy/evidence/MG-672/evidence.json (command, exit code, log sha256, revision per log; home paths replaced by %USERPROFILE% before hashing); core-release build skipped (research-only, B6)
- [ ] T013 Confirm `grep -c "\- \[ \]" specs/672-mg-672-stored-round-5-critique-subset-read-through-the/checklists/*.md` prints 0 per file, merge main, and send the P9 report

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T010 → T011 → T012 → T013; T009 any time after T006.
US1 is the MVP; US2 and US3 extend the same builder file, so they are sequential.

## Parallel opportunities

T009 (README) is the only task on a disjoint file.
