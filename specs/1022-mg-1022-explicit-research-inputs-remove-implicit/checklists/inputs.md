# Explicit Inputs Requirements Quality Checklist: MG-1022

**Purpose**: Unit tests for the requirements of the explicit research inputs (R8F07-AC04 part)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer judged the requirement item satisfied (not implementation done). Defaults: standard depth,
PR reviewer.

## Requirement Completeness

- [x] CHK001 - Is every implicit docs default of the in-scope readers listed with its command and new option? [Completeness, Spec §FR-001, contracts/explicit-inputs.md]
- [x] CHK002 - Are inputs that stay implicit but are not docs (corpus sources list, v1 fixtures folder, pinned digest) explicitly declared out of scope? [Completeness, Spec §Clarifications, Edge Cases]
- [x] CHK003 - Are the schema/help changes of the six commands required? [Completeness, Spec §FR-004]
- [x] CHK004 - Is caller migration required for every in-repository caller kind (experiment wrappers, CMake tests, runbooks)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [x] CHK005 - Are the refusal code, exit, message format and ordering of multiple missing inputs specified? [Clarity, Spec §FR-002]
- [x] CHK006 - Is "before any file is opened" stated for the refusal? [Clarity, Spec §FR-002]
- [x] CHK007 - Is the negative wording of the no-docs-read requirement unambiguous? [Clarity, Spec §FR-003]
- [x] CHK008 - Are the scanned files of the docs-reads check named? [Clarity, Spec §Clarifications, Key Entities]

## Requirement Consistency

- [x] CHK009 - Do SC-002's 8 cases match the 8 contract rows? [Consistency, Spec §SC-002, contracts/explicit-inputs.md]
- [x] CHK010 - Is `--p1 none` consistent with "missing input" refusal? [Consistency, Spec §Edge Cases, FR-001]

## Acceptance Criteria Quality

- [x] CHK011 - Is "reference-equal output" defined (what is compared, against which run)? [Measurability, Spec §SC-001, US1]
- [x] CHK012 - Is the caller count for SC-004 defined as a recorded, searchable number? [Measurability, Spec §SC-004]

## Scenario, Edge and Safety Coverage

- [x] CHK013 - Is the holdout safety rule stated (no test creates, lists or reads out/r6-holdout or its backup; holdout path refusal kept)? [Safety, Spec §FR-007, Edge Cases]
- [x] CHK014 - Is the planted docs dependency (negative of R8F07-AC04) specified with its expected report? [Coverage, Spec §US3]
- [x] CHK015 - Is historical mode explicitly handed off with its owner feature? [Scope, Spec §Edge Cases]
- [x] CHK016 - Is the WIN start rule (implement only after the lead's go) recorded? [Dependency, Spec §Status, Assumptions]

## Notes

- Review 2026-12-09: 16/16 met. Fixed during review: non-docs implicit inputs declared out of scope (CHK002), FR-003
  negative wording (CHK007), `--p1 none` stated as explicit (CHK010), SC-001 reference-equal defined (CHK011).
- `/speckit-implement` reads these markers; it does not modify them.
