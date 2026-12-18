---

description: "Task list for MG-3626 experiment target card (implemented; tasks map to the built files and tests)"
---

# Tasks: Experiment target card schema (MG-3626)

**Input**: Design documents from `specs/3626-mg-3626-experiment-target-card-schema/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/target-card.md

**Tests**: Requested by the spec (SC-005): CTest `core.experiment_card`.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [X] T001 Register CTest `core.experiment_card` (experiment Python `-I -B` running scripts/experiments/review/tests/card_test.py, `MG_BIN_DIR` for `mg_evidence`) in tests/cli/CMakeLists.txt, and list card.py with the experiment scripts in src/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Create scripts/experiments/review/card.py with FIELDS, OPTIONAL, PROTECTIONS, WRITERS (claude|codex|tool|hand), EDIT_FIELDS (pitch, start, release, velocity), MENU (funk; industrial adds arrangement.section_contrast), INDUSTRIAL_LOCKED (METAL, IMPACT), `require` and `digest` (canonical JSON sha256 through review_evidence)
- [X] T003 Add row helpers `term_values`, `term_points`, `edit_fields`, `bundle_fields`, `key_status` in scripts/experiments/review/experiment.py

## Phase 3: User Story 1 - Requests without a card keep working (P1)

- [X] T004 [US1] Make `card.validate` return None for a plan without a card and refuse "guards need a card", and add "card" and "guards" to the allowed plan keys in scripts/experiments/review/card.py and scripts/experiments/review/experiment.py
- [X] T005 [US1] Test a card-less plan and guards without a card in scripts/experiments/review/tests/card_test.py

## Phase 4: User Story 2 - Fix the target before comparing (P1)

- [X] T006 [US2] Implement `validate(plan, weights, lead)` per FR-002..FR-007 ("card.terms names one or two terms", "minimum must be above 0", "is reported only, not a card term", "no card menu for the <p> profile yet", "card.unit linked_group needs declared groups", lead match, sound rules, guards {profile, sha256}) returning the card digest, called from `normalized` in scripts/experiments/review/card.py and scripts/experiments/review/experiment.py
- [X] T007 [US2] Implement `check_terms(card, parent, weights, key_status)` (known, room > 0, minimum <= room; industrial scale_alignment needs key status "declared") and record `card_refused` once per run, emptying the shortlist when set, in scripts/experiments/review/card.py and scripts/experiments/review/experiment.py
- [X] T008 [US2] Record `card_sha256` in the result in scripts/experiments/review/experiment.py
- [X] T009 [US2] Test every refusal variant, the parent checks and the digest change in scripts/experiments/review/tests/card_test.py

## Phase 5: User Story 3 - Protections refuse forbidden edits before scoring (P1)

- [X] T010 [US3] Implement `frozen_breach` and `lane_breach` (card locked_lanes, industrial default METAL/IMPACT, industrial start changes off the lead lane) in scripts/experiments/review/card.py
- [X] T011 [US3] Refuse breaching choices as invalid before scoring ("changes card-frozen fields: ...", "refused before scoring: ...") in scripts/experiments/review/experiment.py
- [X] T012 [US3] Test frozen and lane breaches in scripts/experiments/review/tests/card_test.py

## Phase 6: User Story 4 - Reports show which terms moved (P1)

- [X] T013 [US4] Implement `outcome(...)` (term rows with delta, minimum, met; labels per FR-011; better per FR-012 with pending_sound; velocity_points; chart_points; register) in scripts/experiments/review/card.py
- [X] T014 [US4] Attach `term_values`, `points`, `edit_fields` to each scored row and `card_outcome` with chart points moved against the parent in scripts/experiments/review/experiment.py
- [X] T015 [US4] Test velocity-only, timing labels, met/missed (063-s001, 193-s002 numbers), term_missing, pending_sound, level_changed and register in scripts/experiments/review/tests/card_test.py

## Phase 7: User Story 5 - Guards, hidden from the editor (P2)

- [X] T016 [US5] Implement guards G1 (report-only; open, pass or fail from an optional hookguard verdict), G2, G3 (not_measured when the parent lacks the metric), industrial I1, I4, I5, I6, I7, I9 and midi_gate, and `editor_view` without `guards`, in scripts/experiments/review/card.py
- [X] T017 [US5] Test hidden guards, G1/G2/G3 outcomes and the industrial card (menu, lane breaches, I1 key rule, I7 open, I9 pass and fail, midi_gate) in scripts/experiments/review/tests/card_test.py

## Phase 8: Polish & Cross-Cutting

- [X] T018 [P] Document the card, guards and card_outcome in the experiment section of docs/cli/README.md
- [X] T019 Confirm labels never change `eligible`, the strict shortlist (other than `card_refused`) or the 0.90 gate in scripts/experiments/review/experiment.py
- [X] T020 Run `core.experiment_card` and `core.experiment_contract` in the Release suite per quickstart.md (2026-12-17, slot-5 on feat/quick-nine at proto d61fa0ca5, Release Ninja build: core.experiment_card and core.experiment_contract passed)

## Dependencies

- T001-T003 first. US1 before US2 (same validate function). US3 and US4 depend on T006. US5 depends on T013.

## Parallel Example

- T018 (README) in parallel with any card.py task; T010 and T013 touch different functions of card.py but the same file, so run in order.

## Implementation Strategy

MVP: US1 + US2 + US3 (compatibility, pinned target, protections); then US4 reporting and US5 guards.

## Verification (speckit-implement, 2026-12-17)

Checked against main 2a88e4b76; scripts/experiments/review is unchanged since gate 20261217T051341Z, where
`core.experiment_card` and `core.experiment_contract` passed. card.py holds validate, check_terms, frozen_breach,
lane_breach, outcome (labels, guards, better with pending_sound) and editor_view; experiment.py refuses frozen and
lane breaches before scoring, records card_refused once and card_sha256, and attaches card_outcome; labels only feed
card_outcome. T020 waits for the local Release run on this branch.
