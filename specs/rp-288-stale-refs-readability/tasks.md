# Tasks: Stale references and readable research code and docs (cleanup lane D)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md),
[quickstart.md](quickstart.md). Tests: the quickstart checks only (no product tests; no builds).

## Phase 1: Setup

- [ ] T001 Create the lane folder with a README naming each output: docs/lab/research-review-audit/lane-d/README.md

## Phase 2: Foundational

- [ ] T002 Run the stale-reference scan (scratch script, `python -I`, holdout filtered) over research `.md` files
  against origin/main 6ffe60140 and keep its raw output in the scratch folder

## Phase 3: User Story 1 - living docs without missing files (P1)

Independent test: quickstart step 2.

- [ ] T003 [US1] Fix the stale paths in living reference pages (free-text cells only) in docs/lab/reference/mcp/protocol.md,
  docs/lab/reference/mcp/end-to-end.md, docs/lab/reference/guides/engines.md, docs/lab/reference/guides/developer-architecture.md,
  docs/lab/reference/architecture/portability.md, docs/lab/reference/architecture/boundaries.md
- [ ] T004 [US1] Add a dated note for the moved paths in docs/lab/pipeline-map.md (map text kept as written)
- [ ] T005 [US1] Write the classified rows (`file`, `line`, `kind`, `token`, `class`, `action`) and per-folder counts
  in docs/lab/research-review-audit/lane-d/stale-refs.tsv

## Phase 4: User Story 2 - commit ids resolve (P1)

Independent test: rerun the resolution query listed in the output file.

- [ ] T006 [US2] Write the commit-id resolution result for the RP-187 file list in
  docs/lab/research-review-audit/lane-d/commit-ids.md

## Phase 5: User Story 3 - readable research Python (P2)

Independent test: quickstart step 3.

- [ ] T007 [US3] Capture the before output of docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py (TSV and
  printed lines) in the scratch folder, then restore the committed TSV
- [ ] T008 [US3] Replace the four regex calls that have a plain equivalent in
  docs/lab/research-review-audit/agents-1210b/b104-make-tsv.py (whitespace collapse, owner word test, two table-row tests)
- [ ] T009 [US3] Capture the after output, compare byte for byte, restore the committed TSV
- [ ] T010 [US3] Write the script findings, regex dispositions (all 16 research sites and the one research doc
  pattern) and the equivalence result in docs/lab/research-review-audit/lane-d/python-readability.md

## Phase 6: User Story 4 - engineering asks (P2)

Independent test: quickstart step 4.

- [ ] T011 [P] [US4] Write the per-file findings for scripts/experiments (lines, regex lines, long and branchy
  functions, proposed change, equivalence test) in docs/lab/research-review-audit/lane-d/experiments-readability.tsv
- [ ] T012 [US4] Write the asks (file:line, change, acceptance) in docs/lab/research-review-audit/lane-d/engineering-asks.md

## Phase 7: User Story 5 - folder layouts (P3)

Independent test: quickstart step 5.

- [ ] T013 [P] [US5] Recount readers of the 539 RP-237 records and write
  docs/lab/research-review-audit/lane-d/history-move-list.tsv
- [ ] T014 [P] [US5] Write the offline song index proposal with per-folder counts and readers in
  docs/lab/research-review-audit/lane-d/offline-song-index.md

## Phase 8: Polish

- [ ] T015 Run quickstart steps 1-6 and write the proposed status of all eight items in
  specs/rp-288-stale-refs-readability/status.md

## Dependencies

T001-T002 first; US1 (T003-T005) and US2 (T006) next; US3 T007 before T008 before T009 before T010; US4 and US5 are
independent; T015 last. Commit after every task.

## Implementation strategy

MVP: US1 and US2 (the two P1 stories). Then US3, US4, US5.
