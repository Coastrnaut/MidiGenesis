# Comment Rule Requirements Checklist: plain-English public interfaces

**Purpose**: Unit tests for the requirements of MG-1168 (public scope, comment placement, history-only rule, command descriptions, baseline, pinned files, comments-only change)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Clarity

- [x] CHK001 - Are "detail or internal namespaces" named precisely (which namespace names count as not public)? [Clarity, Assumptions, Spec §FR-001]
- [x] CHK002 - Is "public class scope" defined, including the struct/class default access difference? [Clarity, Spec §FR-001]
- [x] CHK003 - Is "contiguous group" for overloads defined (no blank line between)? [Ambiguity, Edge Cases]
- [x] CHK004 - Are the removed tokens of FR-011 (id forms, date form, path form) defined in plain terms? [Clarity, Spec §FR-011]
- [x] CHK005 - Is FR-003's SHOULD (musical intent) distinguished from what the check enforces? [Clarity, Spec §FR-003]

## Requirement Completeness

- [x] CHK006 - Is the program and command form of the check named? [Gap, Spec §FR-005]
- [x] CHK007 - Are the baseline's file location, format and "never raised" rule stated? [Gap, Spec §FR-009]
- [x] CHK008 - Is the way the check reads tool command descriptions (built tool output vs source) stated? [Gap, Spec §FR-012]
- [x] CHK009 - Are exit codes and a run-time bound stated? [Gap]
- [x] CHK010 - Is the pinned set defined by named sources? [Completeness, Spec §FR-006]

## Requirement Consistency

- [x] CHK011 - Does FR-005 ("fail on any uncommented") agree with FR-009 (fail only on growth until 0)? [Conflict, Spec §FR-005, §FR-009]
- [x] CHK012 - Does US3's pinned list (workspace schema SQL) match the scope of include/ headers, where no SQL lives? [Consistency, US3]
- [x] CHK013 - Does FR-008 (comments only) allow the command-table change FR-012 needs in the tools? [Conflict, Spec §FR-008, §FR-012]

## Acceptance Criteria Quality

- [x] CHK014 - Is SC-001 tied to the point at which the count must be 0 (recording pass)? [Measurability, Spec §SC-001, §FR-009]
- [x] CHK015 - Is FR-008's "every test result unchanged" turned into a named evidence check? [Measurability, Spec §FR-008]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are history notes found in comments on declarations that already count (three words remain) addressed? [Coverage, Spec §FR-003]
- [x] CHK017 - Are commands of tools not in the four-tool list (for example the daw or release tools) explicitly out of scope? [Coverage, Spec §FR-004]
- [x] CHK018 - Is a header-only macro declaration (Edge Cases) covered by a planted fixture or stated rule? [Edge Case, Spec §FR-007]

## Dependencies and Assumptions

- [x] CHK019 - Is the start condition after MG-1029/1030 stated with its effect if they slip? [Dependency, Assumptions]
