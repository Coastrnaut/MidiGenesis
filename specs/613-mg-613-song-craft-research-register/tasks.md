# Tasks: MG-613 Song craft research register

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/round5-research-check.md, quickstart.md
**Tests**: required (test-first; executable checker with negative self-test)

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-613/` and `docs/round5/research/` directories

## Phase 2: Foundational (checker first, red phase)

- [X] T002 Write `scripts/round5_research_check.py` per contracts/round5-research-check.md (rules structure, coverage, row, evidence, range, lab-index, limits, fabrication, hygiene; exit 0/1/2; summary line `round5 research MG-613: 32/32 features, ...`)
- [X] T003 Add `--self-test` to `scripts/round5_research_check.py`: load the real note and register, apply at least 10 in-memory mutations (drop a row, duplicate a row, empty a limit, unknown source ID, missing path, uncited new source, informs mismatch, stale lab-index path, drop the no-listening section, add a fabrication phrase, add a user-profile path, add a key-shaped string, remove limit bullets) and require each to raise its rule
- [X] T004 Run the checker before the note exists and save output and exit code to `.autonomy/evidence/MG-613/red-phase.log` (expected exit 2)

## Phase 3: User Story 2 - published sources (P2, needed by US1 evidence)

**Independent test**: `python -I scripts/research_check.py` exits 0.

- [X] T005 [US2] Minimal edit to `scripts/research_check.py`: `ROUND5 = MG-612..MG-643` in `ALLOWED_SET` and in the feature-map iteration; error strings "MG-137..MG-643"
- [X] T006 [US2] Add S1100..S1128 to `docs/research/sources.json` (all REQUIRED fields plus method, design_hypothesis, alternatives, test, informs; only metadata seen on the fetched page; DOI "none" when not shown) and Round 5 `feature_map` entries listing every new source informing each feature; add excluded candidates (Adams 2009, Wickelmaier and Umbach 2009)
- [X] T007 [US2] Add the "Round 5 song craft sources (MG-613)" section and a "Round 5 features (sources added so far)" table to `docs/research/source-register.md`, and the two excluded rows, generated from the JSON so both registers agree

## Phase 4: User Story 1 - traceability matrix (P1)

**Independent test**: `python -I scripts/round5_research_check.py` prints 32/32 features and 0 defects.

- [X] T008 [US1] Write `docs/round5/research/song-craft-register.md`: Scope and method; No listening or user research; Lab evidence index (13 docs/lab documents with what they measured and their limits); Traceability matrix (32 rows MG-612..MG-643, evidence = source IDs and backticked repository paths, claim, limit, test); Sources added; Limits; Conflicts and open questions
- [X] T009 [US1] Ensure rows MG-632 and MG-642 state owner listening and the spend cap as pending without implying approval (FR-011)

## Phase 5: User Story 3 - no fabricated listening (P3)

- [X] T010 [US3] Review the note for first-person listening or human-research wording; the fabrication rule and self-test cover it

## Phase 6: Polish and integration

- [X] T011 Create `tests/round5_research.cmake` with `docs.round5_research_mg613` and `docs.round5_research_negative` (PASS_REGULAR_EXPRESSION per contract) and include it from `tests/CMakeLists.txt` after the Round 4 include
- [X] T012 Re-run `cmake --preset windows-msvc`; run the checker, the self-test, `research_check.py` and `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 16`; save logs to `.autonomy/evidence/MG-613/`
- [X] T013 Commit scoped on `feat/mg-613-research-register` (no ledger, CLAUDE.md or docs/lab edits; no attribution trailer)

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008 → T009 → T010 → T011 → T012 → T013. US1 depends on US2
(rows cite the new IDs). T005 and T008 touch different files and could be parallel but are kept sequential for one
agent.

## Implementation strategy

MVP = checker + matrix (US1) on top of the registered sources (US2); US3 is enforced by the same checker.
