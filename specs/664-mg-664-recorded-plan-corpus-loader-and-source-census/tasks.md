# Tasks: Recorded-plan corpus loader and source census (MG-664, R6-220)

**Input**: spec.md, plan.md, data-model.md, contracts/loader-cli.md, research.md, quickstart.md
**Tests**: required (test-first). Named tests: `governance.r6_corpus_loader`, `governance.r6_corpus_census`.

## Phase 1: Setup

- [X] T001 Create folders scripts/r6/corpus/ and tests/r6/corpus/ (no other directory)
- [X] T002 Register governance.r6_corpus_loader and governance.r6_corpus_census (label governance, TIMEOUT 300, PASS_REGULAR_EXPRESSION "corpus loader: OK" / "corpus census: OK") in tests/governance/CMakeLists.txt; re-run `cmake --preset windows-msvc` (configure only)

## Phase 2: Foundational (tests first)

- [X] T003 [P] Write tests/r6/corpus/test_corpus_loader.py: builds a temporary fixture tree shaped like the MG-286 cell, plan, wire and result schemas (2 LLM-arm cells, 1 failed cell, 1 A4 cell, wire dispatch/result pairs, one dispatch without result, result.json copy) with its own sources.json, and asserts US1-3..US1-7, US3-1..US3-4 and US4-1..US4-2 (planted identical duplicate collapsed and counted; planted conflicting duplicate refused exit 2; planted hash mismatch graded `mgl_sha256_mismatch`; planted unknown kind and missing path refused exit 2 with nothing yielded; label `recorded <model> <date>`; sidecar counts, regeneration and pins, planted hand edit fails; single-reader scan on the repo and on a planted script); prints "corpus loader: OK"
- [X] T004 [P] Write tests/r6/corpus/test_corpus_census.py: regenerates the census from the committed evidence and compares it with docs/lab/engineering/rounds/round6/results/corpus-census.json; asserts accepted plans 54/55/46/28 (183, also parsed from the X8 Inputs table of docs/lab/paper/exp/x8-results.md), 0 hash mismatches, unique identities, A4 sharing statement, output-cap section with verdict, no MG-286 cell on P031..P040, holdout_hash_ok; plants a changed evidence file in a temporary copy of one source and requires a difference; asserts the census and the records carry no `request_id`, `key`, reply text or prompt text (FR-012); prints "corpus census: OK"
- [X] T005 Run both named tests before the loader exists and record the failure in .autonomy/evidence/MG-664/red-phase.log

## Phase 3: User Story 1 - One verified, deduplicated recorded set (P1)

**Independent test**: governance.r6_corpus_loader fixture part; census accepted plans.

- [X] T006 [US1] Write scripts/r6/corpus/sources.json (schema `midigenesis.r6.corpus_sources.v1`): ordered sources for the MG-286 Claude and Qwen runs (`mg286_run`), the comparative report (`mg286_report`), run meta (`run_meta`), each MG-375 real-* run (`wire_tree`), MG-642 real-song (`mg642_song`), MG-201 session (`client_session`); scan_roots; default_output_caps (claude 8192, local 16384 with header source); prompt_sets; frozen pins
- [X] T007 [US1] Implement readers, record fields (data-model.md), identities, dedup with conflict refusal, plan hash verification, grades with the closed reason list and the `recorded <model> <date>` label in scripts/r6/corpus/loader.py (`load`, `Corpus.records`, `iter_records`, CLI `records`)
- [X] T008 [US1] Implement refusals `UnknownSource` (unknown kind, missing path) and `ConflictingDuplicate` (exit 2, stderr `corpus: refused: ...`, nothing yielded) in scripts/r6/corpus/loader.py

## Phase 4: User Story 2 - Source census (P1)

**Independent test**: governance.r6_corpus_census.

- [X] T009 [US2] Implement `Corpus.census()` (schema `midigenesis.r6.corpus_census.v1`: sources with aggregate file sha256, metadata files, record counts by kind/provider/arm/prompt/seed/source, accepted plans, hash mismatches, grades, A4, report offline cells, prompt checks, unlisted real-* dirs, sidecar pins) in scripts/r6/corpus/loader.py
- [X] T010 [US2] Implement the output-cap section (cap stops, max_tokens histogram, at_or_above_default, censored_below_default, share bounds, RT-C12-1 verdict) in scripts/r6/corpus/loader.py
- [X] T011 [US2] Implement CLI `census --out/--check` (sorted keys, indent 1, LF, CRLF-normalised compare, exit 0/1/2) and write docs/lab/engineering/rounds/round6/results/corpus-census.json

## Phase 5: User Story 3 - Frozen prompt attribute tables (P2)

- [X] T012 [US3] Implement rule `r6-attr-1` and CLI `attributes --write/--check` in scripts/r6/corpus/loader.py
- [X] T013 [US3] Write scripts/r6/corpus/prompt_attributes.json and scripts/r6/corpus/holdout_attributes.json with `attributes --write`; pin their LF sha256 in scripts/r6/corpus/sources.json; regenerate the census

## Phase 6: User Story 4 - Single reader enforced (P2)

- [X] T014 [US4] Implement the single-reader scan used by tests/r6/corpus/test_corpus_loader.py (every file under scripts/r6/ except corpus/loader.py and corpus/sources.json)

## Phase 7: Polish and evidence

- [X] T015 Merge main (commit at once), re-run `cmake --preset windows-msvc`
- [X] T016 Test-count check: `ctest --preset windows-msvc-release -N -R "^(governance\.r6_corpus_loader|governance\.r6_corpus_census)"` reports Total Tests: 2
- [X] T017 Run the named tests (log .autonomy/evidence/MG-664/named-tests.log) and `ctest --preset windows-msvc-release -R "^(governance|docs)\."` (log governance-docs.log; failures that need built binaries reported as such); core-release build and tests skipped (B6 and research-style lead override: gate covers)
- [X] T018 Write .autonomy/evidence/MG-664/evidence.json (command, exit code, log sha256, revision per log)
- [X] T019 Checklist count: `grep -c "\- \[ \]" specs/664-mg-664-recorded-plan-corpus-loader-and-source-census/checklists/*.md` prints 0 for each file
- [X] T020 Final report (P9)

## Dependencies

T001-T002 → T003-T004 (parallel) → T005 → T006-T008 (US1) → T009-T011 (US2) → T012-T013 (US3; T013 regenerates the census) → T014 (US4) → T015-T020.

## Implementation strategy

MVP is US1+US2 (loader and census); US3 sidecars and US4 scan complete the feature. All in one loader file, so tasks
after T004 are sequential.
