# Tasks: MG-583 AI-first onboarding research

**Input**: design documents in `specs/583-mg-583-ai-first-onboarding-research/`
**Tests**: required (test-first: the spec's acceptance is checker-based; red phase recorded before the note exists)

## Phase 1: Setup

- [X] T001 Create `docs/round4/research/` and `.autonomy/evidence/MG-583/` directories

## Phase 2: Foundational (register range, blocks all stories)

- [X] T002 Extend `tests/scripts/test_research_check.py`: beyond-range feature becomes MG-611; add cases "four-digit ID S1000 accepted" and "five-digit ID S10000 rejected"
- [X] T003 Update `scripts/research_check.py`: `ID_RE = ^S\d{3,4}$`, Markdown drift regex `\*\*(S\d{3,4})\*\*`, allowed features MG-137..MG-610 (Round 4 MG-582..MG-610 optional coverage like Round 3)
- [X] T004 Update `scripts/research_review_check.py`: Round 3+ source regex `^S\d{3,4}$` (number >= 300), inventory/co-creation/decision source regex `S\d{3,4}`

## Phase 3: User Story 1 - decisions traced to sources (P1)

**Independent test**: `python -I scripts/round4_research_check.py --feature MG-583` fails on missing/unregistered sources and passes on the finished note.

- [X] T005 [US1] Write negative self-test `tests/scripts/test_round4_research_check.py` (mutations: drop a topic section, unregistered source ID, empty verification, bad verification kind, owner outside MG-584..MG-610, out-of-range new ID, uncovered owner decision, missing limits, fabrication phrase, missing no-user-research statement, user-profile path, duplicate decision ID, new source not cited)
- [X] T006 [US1] Write `scripts/round4_research_check.py` per `contracts/round4-research-check.md` (decision row: "ID `R4-D` + two digits, unique"; "How verified starts with `test`, `checker`, `inspection` or `owner-review`, then `:`"; "Owners one or more MG-584..MG-610")
- [X] T007 [US1] Run the checker before the note exists; save the failing output as `.autonomy/evidence/MG-583/red-phase.log`
- [X] T008 [P] [US1] Add S990..S1009 to `docs/research/sources.json` with every register field; `informs` MG-583 plus owning features; `feature_map` entries for MG-583 and each owner
- [X] T009 [P] [US1] Add S990..S1009 entries to `docs/research/source-register.md` (Round 4 heading) and the feature-map table rows
- [X] T010 [P] [US1] Add inventory rows S990..S1009 to `docs/round3/research/research-review.md` (Source inventory table)
- [X] T011 [US1] Write `docs/round4/research/onboarding-and-ia.md`: scope and method, no-user-research statement, owner decisions, T1..T7 findings, decision table R4-D01.., conflicts, limits

## Phase 4: User Story 2 - topic and owner-decision coverage (P1)

- [X] T012 [US2] Ensure each topic T1..T7 and OD-R4-1..OD-R4-5 has at least one decision in `docs/round4/research/onboarding-and-ia.md`; checker green

## Phase 5: User Story 3 - parameter derivation sources (P2)

- [X] T013 [US3] Connection decisions in `docs/round4/research/onboarding-and-ia.md` cite S990/S991/S992/S993 (Anthropic models API, context windows, effort) and S994 (LM Studio model list) with field names and null fallbacks

## Phase 6: User Story 4 - no fabricated research (P1)

- [X] T014 [US4] Confirm fabrication mutations are rejected by `tests/scripts/test_round4_research_check.py`

## Phase 7: Polish and verification

- [X] T015 Register `docs.round4_research_mg583` and `docs.round4_research_negative` in new `tests/round4_research.cmake`, included from `tests/CMakeLists.txt` next to `round3_research.cmake`
- [X] T016 Configure and build Release once (`cmake --preset windows-msvc`, `cmake --build --preset windows-msvc-release -j 6`); log to `.autonomy/evidence/MG-583/`
- [X] T017 Run `scripts/research_check.py`, `scripts/research_review_check.py`, both new tests and `ctest --preset windows-msvc-release -R "^(governance|docs|research)\." -j 6`; save logs to `.autonomy/evidence/MG-583/`
- [X] T018 Scoped commit (no push)

## Dependencies

T001 → T002..T004 → T005..T007 (red) → T008..T010 [P] → T011 → T012..T014 → T015..T018.
US2..US4 refine the single note written in US1.

## Implementation strategy

MVP is US1 (checker + sources + note). The other stories are coverage conditions enforced by the same checker.
