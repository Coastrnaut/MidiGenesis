# Requirements Quality Checklist: Commonness-weighted overlap in the screen report

**Purpose**: Reviewer check of the weighting requirements (weight rule, absent case, manifest errors, determinism,
offline and Qt-free) before implementation.
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item satisfied; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Is the weight formula stated exactly, including what N and df count? [Completeness, Spec §FR-002]
- [x] CHK002 - Is the weighted overlap defined with numerator, denominator and rounding? [Completeness, Spec §FR-003]
- [x] CHK003 - Is the report content specified for both the weighted and the absent case? [Completeness, Spec §FR-004]
- [x] CHK004 - Are the limits and validation rules of the background corpus stated (count, labels, provenance)? [Completeness, Spec §FR-001]

## Requirement Clarity

- [x] CHK005 - Is "commonplace" tied to a measurable property of the declared corpus rather than a judgement? [Clarity, Spec §Context]
- [x] CHK006 - Is it stated which lines of a background piece supply its n-grams? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the absent-case reason given as exact text? [Clarity, Spec §FR-004]

## Requirement Consistency

- [x] CHK008 - Do the weighting rules leave the outcome, hit flags and order on the unweighted overlap consistently in spec and clarifications? [Consistency, Spec §FR-005]
- [x] CHK009 - Are provenance and label rules for background pieces consistent with those for reference sources? [Consistency, Spec §FR-001]

## Acceptance Criteria Quality

- [x] CHK010 - Does each ledger acceptance row map to a scenario with its pass fixture and its planted failure (weights all 1, weights inverted, silent equality)? [Acceptance Criteria, Spec §User Stories 1-3]
- [x] CHK011 - Are the success criteria strict inequalities or exact counts that can be checked without judgement? [Measurability, Spec §SC-001..004]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are an empty background list, a piece without screenable lines and a reference line without n-grams covered? [Edge Case, Spec §Edge Cases]
- [x] CHK013 - Are the manifest error classes (validation, I/O, parse) for background entries specified? [Exception Flow, Spec §User Story 3]

## Non-Functional Requirements

- [x] CHK014 - Are offline, 0 USD, read-only, determinism and Qt-free stated? [Non-Functional, Spec §FR-006]
- [x] CHK015 - Is the file naming rule (last path component and sha256 only) stated for background files? [Privacy, Spec §FR-006]

## Dependencies and Assumptions

- [x] CHK016 - Is the source of the weight formula cited and the no-built-in-corpus decision recorded as reversible? [Assumption, Spec §Assumptions]
- [x] CHK017 - Is the MCP tool's unchanged contract recorded as a scope bound? [Assumption, Spec §Clarifications]
- [x] CHK018 - Is the fixture rule (synthetic or project-owned only) stated? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
