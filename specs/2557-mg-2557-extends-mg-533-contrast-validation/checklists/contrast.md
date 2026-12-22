# Contrast Requirements Quality Checklist: MG-2557 Extends MG-533 Contrast validation

**Purpose**: Unit tests for the requirements of the drawn contrast checks (pages, focus and selection, tab bars)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 - Are the pages to be checked defined by a list the spec names (every workspace page) rather than by example? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are the widget kinds counted as "text widgets" listed? [Completeness, Spec §Clarifications]
- [ ] CHK003 - Are the controls whose focus indicator is measured named? [Completeness, Spec §FR-002]
- [ ] CHK004 - Is the capture report's content (row fields and totals) and location specified? [Completeness, Spec §FR-004]
- [ ] CHK005 - Is each of the five ACs mapped to a named test and a planted variant? [Traceability, Spec §User Stories]

## Requirement Clarity

- [ ] CHK006 - Is "measured as drawn" defined (face, text colour, inset) without relying on palette roles? [Clarity, Spec §Clarifications]
- [ ] CHK007 - Is "current tab marked" defined with a measurable threshold? [Clarity, Spec §FR-006]
- [ ] CHK008 - Is the focus indicator threshold stated with what it is compared against? [Clarity, Spec §FR-002]
- [ ] CHK009 - Are targets stated as unrounded ratios? [Clarity, Spec §FR-001]

## Requirement Consistency

- [ ] CHK010 - Are the themes and system schemes consistent between FR-001, FR-005 and the success criteria? [Consistency]
- [ ] CHK011 - Is the disabled-text exemption consistent with MG-533's documented exceptions? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 - Is each success criterion a count or ratio that a test can compute? [Measurability, Spec §SC-001..SC-005]
- [ ] CHK013 - Does the planted-variant requirement say both what must be caught and what MG-533's passed check must miss? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK014 - Are scrolled-out and elided tabs addressed? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is the behaviour defined when the Windows 11 style is missing on the platform? [Edge Case, Spec §Clarifications]
- [ ] CHK016 - Are widgets too small to measure handled (skipped and counted)? [Edge Case, Spec §Edge Cases]

## Non-Functional, Honesty and Scope

- [ ] CHK017 - Is the no-conformance-claim rule stated? [Honesty, Spec §FR-009]
- [ ] CHK018 - Is it stated that fixes change presentation only and never songs, stored projects or setting formats? [Scope, Spec §FR-007]
- [ ] CHK019 - Are the no-process, no-network and offscreen-with-timeout constraints stated? [Non-Functional, Spec §FR-010, FR-011]
- [ ] CHK020 - Is the overlap with MG-2787's canvas measure excluded explicitly? [Scope, Spec §Assumptions]
