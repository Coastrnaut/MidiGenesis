# Status Requirements Quality Checklist: MG-2808 Free space and last saved

**Purpose**: Review the status bar requirements before tasks and implementation
**Created**: 2026-12-21
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the work is built.

## Requirement Completeness

- [ ] CHK001 Is the exact status sentence given for normal, low, unknown-space and nothing-saved cases? [Completeness, Spec §US1, Contract]
- [ ] CHK002 Is the margin named with its value and source (the write guard's)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the hidden state without a song workspace stated? [Completeness, Spec §FR-004]
- [ ] CHK004 Are the refresh triggers listed (save state change, a fixed interval)? [Completeness, Spec §FR-005]

## Requirement Clarity

- [ ] CHK005 Is "below the margin" defined as strictly below, with the at-margin case stated? [Clarity, Spec §US2]
- [ ] CHK006 Are the units and rounding of sizes defined (GB/MB one decimal, MiB for the margin)? [Clarity, Spec §Assumptions]
- [ ] CHK007 Is the time format of "last saved" defined for today and earlier days? [Clarity, Spec §Assumptions]
- [ ] CHK008 Is "once per crossing" for the status message defined? [Clarity, Spec §Clarifications]

## Requirement Consistency

- [ ] CHK009 Does the "last saved" version agree with the version the save badge names? [Consistency, Spec §Clarifications]
- [ ] CHK010 Is the read-only workspace case consistent with the warning rule? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK011 Are SC-001..SC-003 objectively checkable with an injected free space? [Measurability, Spec §SC-001]
- [ ] CHK012 Are planted faults named for the margin comparison and the missing warning? [Measurability, Spec §SC-003]

## Accessibility and Non-Functional

- [ ] CHK013 Is a keyboard route (Tab focus) required, and no new Alt shortcut? [Accessibility, Spec §FR-004]
- [ ] CHK014 Is an accessible name with the same facts required? [Accessibility, Spec §FR-004]
- [ ] CHK015 Is meaning carried by words, not colour only? [Accessibility, Spec §Edge Cases]
- [ ] CHK016 Is it stated that reading the facts never writes to the workspace? [Non-Functional, Spec §FR-006]

## Dependencies and Assumptions

- [ ] CHK017 Is the dependency on MG-335's health report and margin named, with its folder unedited? [Dependency, Contract]
- [ ] CHK018 Is the free-space source (the workspace folder's drive) and its test injection stated? [Assumption, Spec §Clarifications]
