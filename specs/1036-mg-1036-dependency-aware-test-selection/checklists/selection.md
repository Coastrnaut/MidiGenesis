# Selection Requirements Quality Checklist: Dependency-aware test selection (MG-1036)

**Purpose**: Unit tests for the requirements of fail-closed test selection (fallback, freshness, batch honesty,
owner rules)
**Created**: 2026-12-09
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does not mean the
implementation is done. `/speckit-implement` reads these markers but does not change them.

## Requirement Completeness

- [x] CHK001 - Are all full-gate triggers enumerated (unknown path, mapped full, stale row, too many changes)? [Completeness, Spec §FR-004]
- [x] CHK002 - Are the refusal conditions (no repository, unknown base, unreadable listing, malformed map) specified with their outcome? [Completeness, Spec §US2, Edge Cases]
- [x] CHK003 - Is the content of the selection record (verdict, per-path matches, reasons) defined? [Completeness, Spec §FR-002]
- [x] CHK004 - Are the sources of "declared inputs" (arguments, environment, working directory) listed? [Completeness, Spec §FR-003]
- [x] CHK005 - Is the behaviour with no changed paths specified for both smoke on and smoke off? [Completeness, Spec §US2.4]

## Requirement Clarity

- [x] CHK006 - Is "unknown dependency" defined precisely enough to decide a path's outcome without judgement? [Clarity, Spec §FR-004]
- [x] CHK007 - Is "stale map row" defined (selector matching no registered test)? [Clarity, Spec §Clarifications]
- [x] CHK008 - Is the change-set computation (committed vs base, staged, unstaged, untracked; base default) unambiguous? [Clarity, Spec §FR-005, Clarifications]
- [x] CHK009 - Is the pattern syntax and case rule of map rows defined? [Clarity, Spec §Key Entities, Clarifications]
- [x] CHK010 - Are the per-case statuses and the aggregate values (`pass`, `fail`, `incomplete`) and their exit codes defined? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK011 - Is the full-gate fallback consistently the MG-1014 gate tier, equal to the full default run, across FR-004, FR-005 and FR-008? [Consistency]
- [x] CHK012 - Is the "no cached selection or pass" rule consistent between FR-005, FR-006 and US3? [Consistency]
- [x] CHK013 - Is the treatment of skipped cases the same in the Clarifications, US4 and FR-007? [Consistency]
- [x] CHK014 - Does FR-009 (no preset change) agree with the plan's file list and shared-file order S4? [Consistency, Plan]

## Acceptance Criteria Quality

- [x] CHK015 - Is each acceptance id (R8F26-AC01..AC04, R8F03-AC03/AC04) traceable to at least one scenario and one success criterion? [Traceability]
- [x] CHK016 - Can SC-001 (failing set subset of selected set) be measured objectively on the planted fixture? [Measurability, Spec §SC-001]
- [x] CHK017 - Is SC-005 (every non-full row matches a test of the real build) stated with the build it applies to? [Measurability, Spec §SC-005]

## Scenario Coverage

- [x] CHK018 - Are rename (both paths) and delete (old path) scenarios each specified for mapped and unmapped paths? [Coverage, Spec §US3]
- [x] CHK019 - Is the omitted-dependency scenario (test reads an unmapped, undeclared file) specified with its expected fallback? [Coverage, Spec §US3.4]
- [x] CHK020 - Is an early stop (selected case absent from results) specified separately from a skip? [Coverage, Spec §US4.3]

## Edge Case Coverage

- [x] CHK021 - Is the source-root-itself declared input excluded so it cannot select every change? [Edge Case, Spec §Edge Cases]
- [x] CHK022 - Is the multiple-row match rule (union, `full` wins) specified? [Edge Case, Spec §Edge Cases]

## Non-Functional and Owner Rules

- [x] CHK023 - Is it stated that docs are never read as a build/test step and that no test registration, tier label or gate changes? [Owner rule, Spec §FR-008, FR-011]
- [x] CHK024 - Is the no-process-start rule for the repository check program and the git-missing SKIPPED (never pass) rule stated? [Constraint, Spec §FR-010, Plan]
- [x] CHK025 - Are custody exclusions (out/, frozen bin-root, holdout) stated? [Security, Spec §FR-011]

## Dependencies & Assumptions

- [x] CHK026 - Is the dependency on MG-1014 tier labels and the MG-1005 listing reader documented, and the MG-1004 divergence noted? [Dependency, Spec §Assumptions]
- [x] CHK027 - Is the assumption that a small conservative map is safe justified by the unknown-path rule? [Assumption, Spec §Assumptions]

## Notes

- Evaluated 2026-12-09 against spec/plan/contract: 25 met as written; CHK014 fixed (FR-009 now states CMakePresets.json is not changed), CHK018 fixed (US3.1 adds the rename to an unmapped path). 27/27.
