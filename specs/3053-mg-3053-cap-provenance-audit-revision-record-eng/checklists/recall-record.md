# Recall Record Checklist: MG-3053

**Purpose**: Requirements-quality review of the compile recall stored with a version
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement text satisfies the item; it does not mean code is done.

## Requirement Completeness

- [x] CHK001 - Are all stored values named (input text, input hash, source identity, event digest)? [Completeness, Spec §FR-001]
- [x] CHK002 - Is it stated that the values are written in the same transaction as the version? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the read-back of each value specified, and what happens on a mismatch? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK004 - Is the digest's content listed exhaustively (what counts and what does not)? [Clarity, Spec §FR-004]
- [x] CHK005 - Are the limits quantified (source 1..128 bytes, no control characters; input up to 1 MiB)? [Clarity, Spec §FR-006]
- [x] CHK006 - Is "source identity" defined (a caller-given portable label, no path check)? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK007 - Is "stored exactly as before" consistent between FR-002, US1 scenario 2 and SC-002? [Consistency]
- [x] CHK008 - Do the clarification on controllers and FR-004 agree? [Consistency, Spec §Clarifications]
- [x] CHK009 - Is the two-version compile (locks declared) rule consistent with "only a compile carries the values"? [Consistency, Spec §Edge Cases, §FR-006]

## Acceptance Criteria Quality

- [x] CHK010 - Are the played-neutral and played edits counted (2 and 6) so the digest rule is measurable? [Measurability, Spec §SC-004]
- [x] CHK011 - Is the planted fault named for the test? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK012 - Is damage detection specified for a changed byte, a wrong kind and a malformed entry? [Coverage, Spec §FR-003]
- [x] CHK013 - Is a score with no notes addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK014 - Are refusals specified to store nothing? [Exception Flow, Spec §FR-006]

## Dependencies, Constraints and Split

- [x] CHK015 - Is the command-line and MCP option recorded as a split rather than left unstated? [Scope, Spec §Clarifications, §Assumptions]
- [x] CHK016 - Is the unchanged song file format (no stored row change) stated? [Constraint, Spec §FR-001]
- [x] CHK017 - Are the exclusions (renderer versions already recorded, replay packages, cross-runtime comparison, no provider, no metric rows) recorded? [Assumption, Spec §Assumptions]

## Notes

- `/speckit-implement` reads these markers and does not change them.
