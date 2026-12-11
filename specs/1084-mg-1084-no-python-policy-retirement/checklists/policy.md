# Policy Requirements Quality Checklist: No-Python policy test, narrow exceptions and retirement

**Purpose**: Test the written requirements for Python file and test detection, exceptions, retirement and safety before tasks and implement.
**Created**: 2026-12-11
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement text meets the item; it does not mean the work is done. `/speckit-implement` reads these marks and does not change them.

## Requirement Completeness

- [ ] CHK001 Are all file forms that count as Python (extensions, letter case) defined? [Completeness, Spec §FR-001]
- [ ] CHK002 Are all forms of "a test runs a Python interpreter" listed (names, paths, launcher, variable)? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the exact allowed set written as a closed list with an approval reference per entry? [Completeness, Spec §FR-003, FR-004]
- [ ] CHK004 Are the inputs the check reads (tracked-file list, test listing, exception, census and retirement files) named? [Completeness, Clarifications, contracts]
- [ ] CHK005 Are every coupling kind to retire (package lookup, interpreter variable, bytecode setter, CI steps) and their locations named? [Completeness, Spec §FR-006, research R3]

## Requirement Clarity

- [ ] CHK006 Is "historical" defined so a reviewer can tell a historical spec file from an active one? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK007 Are "stale exception" and "unapproved exception" defined with measurable conditions? [Clarity, Spec §FR-004, data-model]
- [ ] CHK008 Is the exit behaviour for unreadable input stated (never a pass)? [Clarity, Edge Cases, contracts]

## Requirement Consistency

- [ ] CHK009 Do the policy (FR-011) and MG-1082's census exception set agree on what is allowed at the end? [Consistency, Spec §FR-011]
- [ ] CHK010 Is keeping the freeze-environment record check consistent with removing the bytecode setter? [Consistency, Edge Cases, research R3]
- [ ] CHK011 Is the parked documentation exception treated consistently with CLAUDE.md (inactive, no file)? [Consistency, Spec §FR-003, US2]

## Acceptance Criteria Quality

- [ ] CHK012 Can SC-001 and SC-003 be measured by a text search and the check output? [Measurability, Spec §SC-001, SC-003]
- [ ] CHK013 Is "configure and test without Python on PATH" defined well enough to reproduce (which preset, which tests)? [Measurability, Spec §FR-008, quickstart]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are research-owned docs/lab Python and frozen run inputs covered with who removes them and when? [Coverage, Edge Cases, Assumptions]
- [ ] CHK015 Is a test that runs the Ableton host script covered? [Edge Case, Clarifications]
- [ ] CHK016 Is a file that only mentions Python (docs, comments) excluded? [Edge Case, Edge Cases]

## Safety and Dependencies

- [ ] CHK017 Is it stated that gated specs, `.autonomy/`, repath.cpp, frozen records, research files and holdout paths are not touched? [Safety, Spec §FR-009, FR-010]
- [ ] CHK018 Are predecessors (MG-1083, MG-1048, MG-1050, MG-1085, MG-1082, MG-1020, research F36) and shared-file order (S5, S7) named? [Dependency, Input, plan]
- [ ] CHK019 Is the order "policy passes first, then coupling removed" stated? [Dependency, Spec §FR-006, plan]
