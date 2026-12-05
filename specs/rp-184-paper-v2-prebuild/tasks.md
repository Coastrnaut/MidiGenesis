# Tasks: Paper v2 pre-build (RP-184)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/deliverables.md, quickstart.md
**Tests**: helper checks in gitignored `out/rp184/` (quickstart steps 1-3); no repository tests.

## Phase 1: Setup

- [X] T001 Parse the 42 frozen entries, 80 reasons and round 2 counts; confirm 42/42 entry hashes and 20/20 grade reproduction with `out/rp184/build_data.py` writing `out/rp184/data.json`
- [X] T002 Extract the evidence-pack schema wording (R6-002, R6-090, R6-127, R6-230, R6-242, R6-243) from `docs/lab/round6/prompts.md` and the current script names from `docs/lab/round6/experiments-path-map.md` into notes in `out/rp184/schema-notes.md`

## Phase 2: Foundational (blocks every story)

- [X] T003 Write the preregistered rules (effect classes, rule ids, reason grade, claim aggregation, deviation procedure, freeze statement) in `docs/lab/paper/v2/decision-rules.md`
- [X] T004 Create the empty deviation log with its format in `docs/lab/paper/v2/deviation-log.md`
- [X] T005 Commit decision-rules.md, compute the committed-blob and working-copy sha256 and record them with the date and the statement that no R6-090 output exists in `specs/rp-184-paper-v2-prebuild/status.md`

## Phase 3: User Story 1 - mechanical regrade (P1)

**Independent test**: 80 rows; each row has a current grade and a rule or "unmoved by Round 6"; per-branch grades follow from the rules.

- [X] T006 [US1] Generate `docs/lab/paper/v2/regrade-worksheet.csv` (columns per contracts/deliverables.md) from `out/rp184/data.json` with `out/rp184/make_v2.py`
- [X] T007 [US1] Generate `docs/lab/paper/v2/regrade-worksheet.md` grouped by claim, with best and worst reachable claim grades, from the same script

## Phase 4: User Story 2 - sections 5-7 by substitution (P1)

**Independent test**: placeholder sets of draft and register are equal; 17 contrast entries with six branches each; no Round 6 number.

- [X] T008 [US2] Generate `docs/lab/paper/v2/sections-5-7-draft.md` (section 5 per entry with conditional branches, section 6 regrade, section 7 discussion) with `out/rp184/make_v2.py`
- [X] T009 [US2] Generate `docs/lab/paper/v2/placeholders.md` from the placeholder registry of `out/rp184/make_v2.py`

## Phase 5: User Story 3 - briefs (P2)

**Independent test**: each brief lists inputs, outputs, blinding, method, pass criteria and forbidden actions.

- [X] T010 [P] [US3] Write `docs/lab/paper/v2/redteam-brief.md`
- [X] T011 [P] [US3] Write `docs/lab/paper/v2/factcheck-brief.md`

## Phase 6: Polish

- [X] T012 Write `docs/lab/paper/v2/README.md` (contents, order of use after R6-090, tail effort, conservative rulings R-1..R-n)
- [X] T013 Run `out/rp184/check_v2.py` (row count, placeholder equality, branch count, no Round 6 numbers, quote length, freeze hash) and fix any failure in the generated files
- [X] T014 Confirm with `git status --short` that only `docs/lab/paper/v2/` and `specs/rp-184-paper-v2-prebuild/` changed; update `specs/rp-184-paper-v2-prebuild/status.md` with counts and commit ids

## Dependencies

T001-T002 → T003-T005 (rules frozen before the worksheet and draft cite them) → US1 (T006-T007) → US2 (T008-T009,
reuses the rule ids and worksheet branches) → US3 (T010-T011, parallel) → T012-T014.

## Implementation strategy

MVP is Phase 2 plus US1: frozen rules and the worksheet already make the regrade mechanical. US2 and US3 shorten the
text tail.

## Phase 7: Convergence

- [ ] T015 Add an explicit pass criterion to `docs/lab/paper/v2/redteam-brief.md` per FR-008 (partial)
