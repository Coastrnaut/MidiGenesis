# Tasks: MG-540 Manual accessibility review

**Input**: [spec.md](spec.md), [plan.md](plan.md), [data-model.md](data-model.md)
**Tests**: required (test-first). Red phase in `.autonomy/evidence/MG-540/`.

## Phase 1: Setup

- [X] T001 Read `docs/round3/evaluation/protocol.md` (W7, A1..A8, record form, forbidden wording) and `scripts/evaluation_protocol_check.py` to reuse field names and patterns

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write `scripts/accessibility_review_check.py` (scripts NR1..NR5, HC1..HC3 with all fields; status rules with records `records/<ID>-YYYY-MM-DD.md`; "Performer role `owner` or `P<n>` with Consent record `C<n>`, Date `YYYY-MM-DD`, Source revision `[0-9a-f]{7,40}`"; forbidden claims; limitations per category `automated-finding`, `platform`, `design`; `--self-test`) and register `governance.accessibility_review` and `governance.accessibility_review_negative` in `tests/CMakeLists.txt`
- [X] T003 [P] Write `tests/gui/test_accessibility_review.cpp` (RUN_SERIAL, `MG_DOCS_DIR`): parse the expected-announcement table, compare role and accessible name with the live studio in each listed shell, >= 20 rows, every NR script referenced
- [X] T004 Run both against the missing document; save output as `.autonomy/evidence/MG-540/red-phase.log`

## Phase 3: User Story 1 - Narrator scripts (P1)

- [X] T005 [US1] Write NR1..NR5 and the expected-announcement table in `docs/round3/evaluation/accessibility-review.md`, filling roles and names from the live studio

## Phase 4: User Story 2 - High-contrast scripts (P1)

- [X] T006 [US2] Write HC1..HC3 (studio High contrast theme; Windows contrast theme while running; contrast theme with 200 % text size) in `docs/round3/evaluation/accessibility-review.md`

## Phase 5: User Story 3 - Records and limitations (P1)

- [X] T007 [US3] Record form, naming rule, automated evidence section (labelled automated), remaining limitations table and evidence status in `docs/round3/evaluation/accessibility-review.md`; records naming in `docs/round3/evaluation/records/README.md`; link from `docs/round3/evaluation/protocol.md` (no result change)

## Phase 6: Polish and verification

- [X] T008 [P] Research note `docs/round3/research/mg-540-manual-accessibility-review.md`; sources S783, S784 in the register, sources.json and research-review inventory; `python -I scripts/research_check.py`
- [X] T009 Release build of the new test (-j 16); `ctest -R "accessibility_review|evaluation_protocol|^(governance|docs)\."`; logs in `.autonomy/evidence/MG-540/` with README (automated scope; owner walkthrough pending)

## Dependencies

T001 -> T002/T003 (parallel) -> T004 -> T005 -> T006 -> T007 -> T008/T009. MVP: US1..US3 together (one document).

## Optional real validation (owner only, not automated)

- NR1..NR5 and HC1..HC3 performed by the owner and recorded in `docs/round3/evaluation/records/`; MG-315 W7, A3..A6, A8 stay pending until then.
