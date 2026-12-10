# Move and Install Requirements Quality Checklist: MG-1020

**Purpose**: Unit tests for the requirements of the host-script move, the install-tree test and the docs-absence rule
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` = reviewer judged the requirement item satisfied (not implementation done). Defaults: standard depth,
PR reviewer.

## Requirement Completeness

- [ ] CHK001 - Are both old and new paths of each moved script stated? [Completeness, Spec §FR-001]
- [ ] CHK002 - Are all callers that must change named (owner commands, allow-list, comments, README)? [Completeness, Spec §FR-002..FR-004]
- [ ] CHK003 - Is the install location's required properties (spaces, non-ASCII) specified? [Completeness, Spec §FR-005]
- [ ] CHK004 - Is the minimal search path for installed runs defined per platform? [Completeness, Spec §FR-005, Edge Cases]
- [ ] CHK005 - Is the content of the installed-tree manifest defined? [Completeness, Spec §FR-006, Key Entities]

## Requirement Clarity

- [ ] CHK006 - Is the docs-absence rule stated precisely enough to evaluate (exit code, which streams, which strings)? [Clarity, Spec §Key Entities]
- [ ] CHK007 - Is "exports MIDI" defined with a pass condition? [Clarity, Spec §Clarifications]
- [ ] CHK008 - Are the generation arguments (preset, seed) fixed? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 - Is the host-required Python exception consistent with the project's no-Python rule (declared, one folder)? [Consistency, Spec §FR-003]
- [ ] CHK010 - Do the AC04 scope limits (product subset) agree with the master plan's split to F41/F42? [Consistency, Spec §US3]

## Acceptance Criteria Quality

- [ ] CHK011 - Is the byte-equality comparison between installed and build-tree output measurable? [Measurability, Spec §SC-002]
- [ ] CHK012 - Is the planted negative defined so it must fail the same rule the real runs pass? [Measurability, Spec §US3, SC-003]
- [ ] CHK013 - Is the unchanged-bytes requirement verified against an independent digest? [Measurability, Spec §SC-001]

## Scenario and Edge Coverage

- [ ] CHK014 - Is the treatment of historical records naming the old paths stated? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 - Is it stated that owner host qualification is not run? [Scope, Spec §Assumptions]
- [ ] CHK016 - Is the test's write scope (scratch only; no checkout, out/ or holdout) stated? [Non-Functional, Spec §Edge Cases]
- [ ] CHK017 - Is the outcome specified when the install step itself fails (no product runs, reason reported)? [Exception Flow, Gap]
