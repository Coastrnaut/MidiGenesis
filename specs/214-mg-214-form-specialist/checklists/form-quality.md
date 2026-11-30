# Form Specialist Requirements Quality Checklist: MG-214

**Purpose**: Reviewer-owned unit tests for the MG-214 requirements (form-aware checks, recurrence constraints, theme return, contrast, development, climax, locks, offline default, provenance, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality criterion satisfied; it does not mean the implementation is complete. Generated unchecked; `/speckit-implement` reads but never toggles these markers.

## Requirement Completeness

- [x] CHK001 - Are all per-section attributes (bars, energy, density, similarities, role, letter) and every finding code enumerated? [Completeness, Spec §FR-001, §FR-002, Data model]
- [x] CHK002 - Are all four recurrence constraint kinds defined with their met / violated / unknown conditions? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 - Are refusal codes specified for every request error path (unknown device, section, reference, track; same target and reference; override engine; polyphonic reference; locks; infeasible)? [Completeness, Spec §US3, §US4]
- [x] CHK004 - Is the allowed change region defined for each device? [Completeness, Spec §FR-004, Clarifications]

## Requirement Clarity

- [x] CHK005 - Is the similarity measure defined precisely enough to recompute by hand, including transposition invariance and unequal section lengths? [Clarity, Clarifications]
- [x] CHK006 - Are the role thresholds and the reference choice (earliest best section) unambiguous? [Clarity, Clarifications]
- [x] CHK007 - Is the letter scheme syntax (whitespace labels or letter runs with primes) and its derivation into constraints unambiguous? [Clarity, Clarifications]
- [x] CHK008 - Is "climax" defined from declared energy, with the tie rule stated? [Clarity, Spec §Assumptions]
- [x] CHK009 - Are the scoring formulas for each device stated? [Clarity, Clarifications]

## Requirement Consistency

- [x] CHK010 - Do candidate confirmations use the same thresholds as the review roles and constraint checks? [Consistency, Spec §FR-005]
- [x] CHK011 - Is the return device's change to the reference section (theme velocity) consistent with "allowed region" and minimal change? [Consistency, Spec §FR-004, research.md]

## Acceptance Criteria Quality

- [x] CHK012 - Can SC-001 (correct classification, violated scheme constraints at the right bar) be verified by an independent recount? [Measurability, Spec §SC-001]
- [x] CHK013 - Can SC-002 (device confirmed, 0 changed notes outside the allowed region) be checked from note lists alone? [Measurability, Spec §SC-002]
- [x] CHK014 - Is "exact restatement" in SC-003 defined (absolute pitches, onsets, durations over shared bars)? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK015 - Are empty sections, drum-only material, unequal section lengths and unknown similarity covered? [Edge Case, Spec §Edge Cases]
- [x] CHK016 - Is behaviour defined for sections too short for the algorithmic-form strategies? [Edge Case, Spec §Edge Cases]
- [x] CHK017 - Is the return device's behaviour after earlier transactions (recompilation changing other notes) defined? [Edge Case, Spec §Edge Cases]
- [x] CHK018 - Is a scheme whose label count differs from the section count handled without inventing constraints? [Exception Flow, Spec §US2]

## Non-Functional, Locks, Offline and Provenance

- [x] CHK019 - Are lock refusals and locked-note survival stated for transactions and plan revisions, including after approval? [Coverage, Spec §FR-007]
- [x] CHK020 - Is the offline deterministic default stated, with optional, bounded, mock-labelled commentary and no network by default? [Coverage, Spec §FR-009, Constitution II]
- [x] CHK021 - Are the attempt bound and candidate limit quantified? [Non-Functional, Spec §FR-006]
- [x] CHK022 - Are S017, S028 and S062 cited and is it stated that no themes or forms are copied and no quality claim is made? [Provenance, Spec §Assumptions]
- [x] CHK023 - Are new section structure, boundary transitions, harmony plans and audio analysis explicitly out of scope? [Scope, Spec §Assumptions]

## Evidence and Regression

- [x] CHK024 - Are red-phase and feature-check evidence paths specified? [Traceability, plan.md]
- [x] CHK025 - Is preservation of existing Debug, Release and core-only suites an acceptance criterion? [Regression, Spec §SC-004]

## Notes

- Reviewer-owned; items intentionally left unchecked for the lead.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; spot-checked transposition-invariant section similarity with exact theme returns via MGL themes, explicit genre targets with transparent exceptions and refused imitation hints, the critic's tested independence (same findings with or without the proposer's rationale) and its listening-claim guard, and revision patches kept only when the targeted deviation shrinks inside the window; private dry runs plus the MG-202 lock invariant throughout.
