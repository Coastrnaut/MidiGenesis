# Canonical Formatter Requirements Quality Checklist: MG-156

**Purpose**: Reviewer-owned "unit tests for requirements" for MG-156 (parse-format-parse identity, determinism, migration or refusal, comments policy, constraints, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the implementation is complete. `/speckit-implement` reads but never sets these markers.

## Requirement Completeness

- [x] CHK001 - Is the canonical text layout specified for every construct, including MG-152..155 additions? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 - Is every value that the text form cannot express enumerated with its refusal behaviour? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 - Are the fields of the legacy format, their mapping and the dropped fields fully listed? [Completeness, Spec §Clarifications]

## Requirement Clarity

- [x] CHK004 - Is "identical plan" defined precisely (canonical JSON equality, source locations excluded)? [Clarity, Spec §FR-002]
- [x] CHK005 - Is the identification rule for a legacy (version 0) document unambiguous? [Clarity, Spec §Clarifications]
- [x] CHK006 - Are number and string spelling rules stated exactly enough to be reimplemented? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [x] CHK007 - Is the formatter's canonical JSON consistent with the MG-147 canonical dump contract (§8)? [Consistency, Spec §FR-004]
- [x] CHK008 - Do normalizations on load (e.g. CLEAR target) avoid changing the meaning of earlier valid documents? [Consistency, Spec §FR-008]
- [x] CHK009 - Is the "never silently migrated" rule of the MG-147 versioning section consistent with the new migration behaviour (explicit, reported)? [Consistency, Conflict]

## Acceptance Criteria Quality

- [x] CHK010 - Are the golden canonical text and the migration oracles required to be hand-written, independent of the formatter? [Measurability, Spec §SC-002, SC-004]
- [x] CHK011 - Is the generated-plan property test sized and its coverage of constructs stated? [Measurability, Spec §SC-001]

## Scenario and Edge Case Coverage

- [x] CHK012 - Are refusal paths defined for newer, explicit-zero, negative, non-integer and missing versions and for unknown documents? [Coverage, Spec §FR-006]
- [x] CHK013 - Are keyword-named identifiers, escapes in titles, nested repeat groups and tuplet durations addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Is the comments policy defined for block and line comments and for sources with no comments? [Coverage, Spec §FR-007]

## Non-Functional, Constraints and Dependencies

- [x] CHK015 - Is the offline/no-I/O requirement stated (formatting and migration operate on in-memory text only)? [Non-Functional, Spec §FR-009]
- [x] CHK016 - Is it explicit that formatting and migration never touch the score of record, so lock invariants are unaffected? [Constraint, Gap]
- [x] CHK017 - Are dependencies limited to existing in-repo modules with no licence impact? [Dependency, Plan §Technical Context]
- [x] CHK018 - Is preservation of historical fixtures, canonical JSON bytes and diagnostics explicit? [Regression, Spec §FR-008]
- [x] CHK019 - Is the required evidence (red-phase log, Debug/Release/core gate logs with test counts) named? [Evidence, Gap]

- Lead review 2026-11-30 (lead session, independent of the implementing agent, not a human): items re-read against spec, plan, research and the MGL contract (sections 7-9); spot checks of explicit-only migration vs the MG-147 versioning rule, compile-time channel-exhaustion refusal, the justified same-pitch overlap refusal (FR-005) and transactional lock refusals; all items confirmed.
