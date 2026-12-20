# Build and Release Tooling Requirements Checklist: Packaged start smoke (MG-1734)

**Purpose**: Unit tests for the requirements of the packaged-start test (coverage of AC-5, failure path, honesty,
offline, registration lists)
**Created**: 2026-12-20
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality item met; it does not mean the work is done.

## Requirement Completeness

- [ ] CHK001 Are both starts named by AC-5 (CLI `--version` exit 0, studio window start with no loader error) required explicitly? [Completeness, Spec §FR-001]
- [ ] CHK002 Is "without the Qt build tools" defined in checkable terms (search path entries, removed variables)? [Completeness, Spec §FR-003]
- [ ] CHK003 Is "from the zip" covered by a requirement that the check runs on a zip, not only on a folder? [Completeness, Spec §FR-002]
- [ ] CHK004 Is the failure named by the ledger ("a loader error on start") required as a planted negative case? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 Is "loader error" defined with a concrete exit status? [Clarity, Spec §Clarifications]
- [ ] CHK006 Is "opens offscreen" interpreted explicitly for a test that starts no real program, with the real start placed elsewhere? [Clarity, Spec §Clarifications, §FR-006]
- [ ] CHK007 Are the launch-plan line format and the start-log line format defined? [Clarity, Data model]

## Consistency and Scope

- [ ] CHK008 Do the spec and plan agree that no product, package check or gate behaviour changes? [Consistency, Spec §FR-006, Plan §Summary]
- [ ] CHK009 Is the platform scope (Windows only, with the reason and where other platforms are covered) stated consistently? [Consistency, Spec §Clarifications, §FR-005, Plan §Technical Context]
- [ ] CHK010 Is the stand-in change bounded so the existing install check is unchanged? [Scope, Spec §Assumptions, Research R2]

## Acceptance Criteria Quality

- [ ] CHK011 Are the success criteria measurable (counts of starts covered and planted failures caught, time bound)? [Measurability, Spec §SC-001..003]
- [ ] CHK012 Is the pass line of the test named, and is a failure required to give a non-zero exit, not only a missing line? [Measurability, Spec §FR-005, Contract]

## Non-Functional and Governance

- [ ] CHK013 Are offline operation and no live model or provider call required? [Non-functional, Spec §FR-005]
- [ ] CHK014 Are the registration lists the governance checks need (Windows-only registry, core-step dropped list, test-honesty entry) required? [Completeness, Spec §FR-005, Plan §Source Code]
- [ ] CHK015 Is it required that the test writes only under its own work folder and starts no window? [Non-functional, Spec §Edge Cases]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
