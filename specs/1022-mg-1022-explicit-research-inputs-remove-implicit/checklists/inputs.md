# Explicit Inputs Requirements Quality Checklist: MG-1022

**Purpose**: Unit tests for the requirements of the explicit research inputs (R8F07-AC04 part)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer judged the requirement item satisfied (not implementation done). Defaults: standard depth,
PR reviewer.

## Requirement Completeness

- [ ] CHK001 - Is every implicit docs default of the in-scope readers listed with its command and new option? [Completeness, Spec §FR-001, contracts/explicit-inputs.md]
- [ ] CHK002 - Are inputs that stay implicit but are not docs (corpus sources list, v1 fixtures folder, pinned digest) explicitly declared out of scope? [Completeness, Spec §Clarifications, Edge Cases]
- [ ] CHK003 - Are the schema/help changes of the six commands required? [Completeness, Spec §FR-004]
- [ ] CHK004 - Is caller migration required for every in-repository caller kind (experiment wrappers, CMake tests, runbooks)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 - Are the refusal code, exit, message format and ordering of multiple missing inputs specified? [Clarity, Spec §FR-002]
- [ ] CHK006 - Is "before any file is opened" stated for the refusal? [Clarity, Spec §FR-002]
- [ ] CHK007 - Is the negative wording of the no-docs-read requirement unambiguous? [Clarity, Spec §FR-003]
- [ ] CHK008 - Are the scanned files of the docs-reads check named? [Clarity, Spec §Clarifications, Key Entities]

## Requirement Consistency

- [ ] CHK009 - Do SC-002's 8 cases match the 8 contract rows? [Consistency, Spec §SC-002, contracts/explicit-inputs.md]
- [ ] CHK010 - Is `--p1 none` consistent with "missing input" refusal? [Consistency, Spec §Edge Cases, FR-001]

## Acceptance Criteria Quality

- [ ] CHK011 - Is "reference-equal output" defined (what is compared, against which run)? [Measurability, Spec §SC-001, US1]
- [ ] CHK012 - Is the caller count for SC-004 defined as a recorded, searchable number? [Measurability, Spec §SC-004]

## Scenario, Edge and Safety Coverage

- [ ] CHK013 - Is the holdout safety rule stated (no test creates, lists or reads out/r6-holdout or its backup; holdout path refusal kept)? [Safety, Spec §FR-007, Edge Cases]
- [ ] CHK014 - Is the planted docs dependency (negative of R8F07-AC04) specified with its expected report? [Coverage, Spec §US3]
- [ ] CHK015 - Is historical mode explicitly handed off with its owner feature? [Scope, Spec §Edge Cases]
- [ ] CHK016 - Is the WIN start rule (implement only after the lead's go) recorded? [Dependency, Spec §Status, Assumptions]
