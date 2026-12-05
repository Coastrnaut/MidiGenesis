---
description: "Tasks for RP-183: theory definitions research input for MG-725"
---

# Tasks: Theory definitions research input for MG-725 (RP-183)

**Input**: `specs/rp-183-theory-definitions-input/` (spec.md, plan.md, research.md, data-model.md, contracts/, quickstart.md)
**Tests**: test-first with the throwaway checker `out/rp183/check_docs.py` (gitignored, `python -I`), per plan.md.
Deliverable folder: `docs/lab/eng-support/theory-definitions/` (abbreviated `TD/` below).

## Phase 1: Setup

- [X] T001 Create the deliverable folder `docs/lab/eng-support/theory-definitions/` and confirm `out/rp183/` is gitignored
- [X] T002 Write the checker `out/rp183/check_docs.py` (fenced ```json blocks parse; each of the 10 entry headings in TD/definitions.md has "Definition", "Sources", "Disagreements" and "Worked example" parts; the 7 hard-negative labels `hn.contrary_fifths`, `hn.fifths_across_rest`, `hn.fifth_to_twelfth_contrary`, `hn.static_doubled_octave`, `hn.inner_lt_descends`, `hn.crossing_one_onset`, `hn.spacing_exact_octave` appear in TD/definitions.md and TD/fixture-cases.md; all six key classes appear in TD/fixture-cases.md; quoted strings over 15 words are flagged; the forbidden words are absent) and run it first to see it fail (files missing)

## Phase 2: Foundational

- [X] T003 Write the conventions section of `docs/lab/eng-support/theory-definitions/definitions.md` (notation from the Clarifications: 4/4, 1-based bars and beats, scientific pitch names with MIDI numbers C4 = 60, voices S/A/T/B or U/L; onset sampling; ties; rests; compound-interval reduction; motion classes; access-status values `open-full`, `open-secondary`, `metadata-only`)

## Phase 3: User Story 1 - Rule definitions (P1) MVP

**Goal**: one entry per voice-leading and cadence rule with definition, sources, disagreements, recommendation and worked example.
**Independent test**: checker reports the 9 rule entries complete.

- [X] T004 [US1] Entries `vl.parallel_fifths` and `vl.parallel_octaves_unisons` in `docs/lab/eng-support/theory-definitions/definitions.md` (Huron 2001 Part I canon and D21; OMT first species; Hutchinson 26.3)
- [X] T005 [US1] Entry `vl.hidden_outer` in `docs/lab/eng-support/theory-definitions/definitions.md` (Huron Part I and D22; OMT first species)
- [X] T006 [US1] Entries `vl.voice_crossing`, `vl.spacing_upper` and `vl.range` in `docs/lab/eng-support/theory-definitions/definitions.md` (Huron Part I, D14, D15; OMT first species; Hutchinson 26.4, 26.6)
- [X] T007 [US1] Entries `vl.unresolved_leading_tone` and `vl.unresolved_seventh` in `docs/lab/eng-support/theory-definitions/definitions.md` (OMT tendency tones; Hutchinson 26.5, 27.3)
- [X] T008 [US1] Entry `cad.type` (PAC, IAC, HC, PC, DC; phrase-end convention) in `docs/lab/eng-support/theory-definitions/definitions.md` (OMT cadence types; Hutchinson 7.4, 13.1)

## Phase 4: User Story 2 - Hard negatives (P1)

**Goal**: the seven named hard negatives worked out with labels.
**Independent test**: checker finds all 7 labels in definitions.md.

- [X] T009 [US2] Section "Hard negatives" in `docs/lab/eng-support/theory-definitions/definitions.md` with note lists and labels for the 7 cases, each with the definitional choice that makes it a negative

## Phase 5: User Story 3 - Key finding and fixture cases (P2)

**Goal**: profile values with provenance and GAP flags; procedure; ties; confusions; derivations; fixture proposal.
**Independent test**: every profile value row names an open source or carries GAP; all six key classes present.

- [X] T010 [US3] Entry `key.estimate` in `docs/lab/eng-support/theory-definitions/definitions.md` (KK, Temperley 1999, Albrecht-Shanahan values with source and status; correlation and Euclidean procedures; ties; relative/parallel confusions; derivations; label pitfalls)
- [X] T011 [P] [US3] `docs/lab/eng-support/theory-definitions/fixture-cases.md`: per-rule positives and hard negatives with construction parameters, key passages for the six classes (24 keys x 3 lengths), contradiction cases, split and count notes, the no-derivation rule

## Phase 6: User Story 4 - Finding shape (P3)

- [X] T012 [US4] Section "Located-finding JSON shape (proposal)" in `docs/lab/eng-support/theory-definitions/definitions.md` with one parsing JSON example per rule family (voice leading, cadence, key)

## Phase 7: Polish

- [X] T013 [P] `docs/lab/eng-support/theory-definitions/README.md`: status, how engineering uses it, limitations, sources table with access status and licence, register decision
- [X] T014 Run `python -I out/rp183/check_docs.py docs/lab/eng-support/theory-definitions` until it prints OK; confirm the diff touches only the two allowed folders
- [X] T015 Write `specs/rp-183-theory-definitions-input/status.md` and commit with explicit paths

## Dependencies

T001-T003 before all stories; US1 before US2 (hard negatives refer to rule ids); US3 and US4 independent of US2;
T011 and T013 can run in parallel with T012; T014-T015 last.

## Implementation strategy

MVP is US1 (rule entries); then US2, US3, US4, polish. Commit after each phase.
