# Tasks: Regex removal audit: research checkers and docs (RP-227)

**Input**: spec.md, plan.md, research.md, data-model.md, quickstart.md
**Tests**: none requested; quickstart.md checks. Output folder `O` = `docs/lab/research-review-audit/rp-227/`.

## Phase 1: Setup

- [X] T001 Create `O/` and list tracked `.py` under `scripts/experiments/` and `docs/lab/`, and tracked `.md` under `docs/lab` outside `docs/lab/engineering/` (holdout and the run-rulings file excluded)

## Phase 2: Foundational

- [X] T002 Load RP-225 `census.tsv` (eligibility) and RP-189 `inventory.tsv` (doc owner and class)

## Phase 3: User Story 1 - inventory (P1)

**Independent test**: quickstart steps 1-2.

- [X] T003 [US1] Find Python regex sites by research.md D1 (throwaway scan, `python -I`, not committed) and write `O/python-sites.tsv` with the data-model columns, one "import only" row per file that imports without calling, dispositions and routes by D3
- [X] T004 [P] [US1] Find typed patterns by D2 and write `O/doc-patterns.tsv` with the data-model columns, dispositions and routes by D3

## Phase 4: User Story 2 - replacement plan (P2)

**Independent test**: quickstart step 3.

- [X] T005 [US2] For every "replace" row, read the site and write in `O/README.md` the purpose in words, the plain-string replacement in words and one planted pass and one planted fail input (no pattern text)
- [X] T006 [US2] For every research living-doc typed pattern, name the intended named command (MG-1164) or mark it blocked on MG-1164

## Phase 5: User Story 3 - hand-off (P3)

**Independent test**: quickstart step 4.

- [X] T007 [US3] Write the hand-off section of `O/README.md`: per route (MG-1164, MG-1166, MG-1170 via RP-226, Round 8 port list, frozen kept), the row and file counts and the file list

## Phase 6: Replacements (blocked)

- [ ] T008 BLOCKED (this run's no-edit rule; then RP-225's edit blockers for the same scripts: T6 hash checks for b56, final coverage index for b104): apply the plain-string replacements and show identical verdicts and output on the planted inputs
- [ ] T009 BLOCKED (engineering MG-1164: named presets or labels do not exist yet): replace typed test patterns in research living docs with named commands; then recount to 0

## Phase 7: Polish

- [X] T010 Write the method in words and counts in `O/README.md`; run quickstart.md and record results in `specs/rp-227-regex-removal-audit-research/status.md`
- [X] T011 Hand outputs to the research lead for commit (agent does not commit)

## Dependencies

T001 → T002 → T003/T004 → T005/T006 → T007 → T010 → T011. T008, T009 wait on blockers.

## Parallel opportunities

T003 and T004 (different files).

## Implementation strategy

MVP = US1 (inventory with routes). US2 makes research's own replacements ready; US3 gives engineering its lists.
