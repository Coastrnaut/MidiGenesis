# Build Readiness Checklist: Automatic preregistration-deviation report

**Purpose**: Unit tests for the requirements of MG-706 before tasks and implementation (domain set: build)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement-quality item satisfied; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Are all ten Round 5 classes D1-D10 defined with a detectable condition each? [Completeness, Spec §FR-002]
- [x] CHK002 Are the additional plan items (n per arm, exclusions, methods, metrics, stopping rule, seeds) each given a class id? [Completeness, Spec §FR-003]
- [x] CHK003 Is the severity of every class fixed and listed? [Completeness, Spec §FR-004]
- [x] CHK004 Are all fields of the declaration file listed with the classes that use them? [Completeness, Spec §FR-011, data-model]
- [x] CHK005 Is the achieved block that analyses report defined field by field? [Completeness, data-model]
- [x] CHK006 Is the content of the generated section (markers, heading, registry statement, findings, not declared, not checked) specified? [Completeness, Spec §FR-005, §FR-006, contract]
- [x] CHK007 Is the round summary's table and statement specified? [Completeness, Spec §FR-008]
- [x] CHK008 Is the statistics call log specified, including which functions are logged and that nested calls are not? [Completeness, Spec §FR-009]
- [x] CHK009 Is the evidence file named and is it said who writes it? [Gap, plan]

## Requirement Clarity

- [x] CHK010 Is "comparison not run" (D1) defined for a run that achieved some arms but not all, and for a refused run? [Clarity, Spec §FR-002, Edge Cases]
- [x] CHK011 Is the predicate format for fault classes (D5) defined, including what happens with a malformed predicate or an undeclared class? [Clarity, Spec §FR-002, plan]
- [x] CHK012 Is "committed after the run started" (D6) defined with the times compared and their time zone? [Clarity, Spec §FR-002]
- [x] CHK013 Is "impossible predicted direction" (D8) defined by declared invariances, not by judgement? [Clarity, Spec Clarifications Q1]
- [x] CHK014 Is the case-level default for a missing interval unit (D4) stated? [Clarity, plan class table]
- [x] CHK015 Is the order of findings defined so that reports are deterministic? [Clarity, Spec §FR-010, data-model]

## Requirement Consistency

- [x] CHK016 Is the placement in the runner consistent with the rule that the runner does not import the statistics package? [Consistency, plan Placement]
- [x] CHK017 Do the exit codes of the sub-commands match the runner's exit-code set (0, 2, 3)? [Consistency, Spec §FR-012, contract]
- [x] CHK018 Is "deviations never fail a run" (Q3) consistent with FR-005 (outcome and exit unchanged)? [Consistency, Spec §FR-005]
- [x] CHK019 Is the hand-notes rule (Q2) consistent with the regenerate requirement (FR-007) and SC-003? [Consistency]

## Acceptance Criteria Quality

- [x] CHK020 Are the success criteria countable (10 of 10, 0 findings, byte-for-byte notes)? [Measurability, Spec §SC-001..003]
- [x] CHK021 Are the X classes covered by a measurable criterion as well as the D classes? [Gap, Spec §SC-001]
- [x] CHK022 Are the two named tests and their pass lines stated? [Measurability, Spec §SC-004, plan Tests]

## Scenario and Edge Case Coverage

- [x] CHK023 Are the missing-declaration, no-git-history and malformed-file cases defined so that they produce no invented finding? [Coverage, Edge Cases]
- [x] CHK024 Is the case of an older deviations.md without markers covered? [Coverage, Spec US3 AC2]
- [x] CHK025 Is a run with several classes at once covered (all listed, sorted)? [Coverage, Edge Cases]

## Non-Functional Requirements

- [x] CHK026 Are the offline, no-provider, no-studio-call and 0 USD constraints stated? [Non-functional, Spec §FR-010, Q4]
- [x] CHK027 Is it stated that findings and summaries hold no absolute paths or user names? [Gap, privacy]
- [x] CHK028 Are the Python constraints (standard library, `python -I`, existing files) stated? [Non-functional, plan Technical Context]

## Dependencies and Assumptions

- [x] CHK029 Are the predecessors and the frozen-entry assumption (declarations outside the entry text) documented? [Assumption, Spec Assumptions, research R2]
- [x] CHK030 Is it documented why mid-run hash changes are not a separate class? [Assumption, Spec Assumptions]

## Notes

- Review 2026-12-05: CHK009 (evidence file and writer, plan Tests), CHK011 (malformed predicate and undeclared class fail, FR-002 and plan), CHK012 (UTC comparison of commit time and start time, FR-002 and plan), CHK021 (X1-X6 in SC-001) and CHK027 (relative paths only, FR-010) were gaps, fixed in spec.md and plan.md before ticking. All other items were met as written.
- `/speckit-implement` reads checklist state but does not modify markers.
