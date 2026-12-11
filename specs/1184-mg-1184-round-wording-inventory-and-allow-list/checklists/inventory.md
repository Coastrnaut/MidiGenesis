# Inventory Requirements Checklist: Round wording inventory and allow-list

**Purpose**: Unit tests for the requirements of MG-1184 (matching rules, shared allow-list files and reasons, registration paths, counts and recount, read-only)
**Created**: 2026-12-10
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the work is implemented.

## Requirement Completeness

- [x] CHK001 - Are the exact file names in the shared folder docs/lab/history-words/ named for every list the command reads (research's and engineering's)? [Completeness, Spec §FR-005, Clarifications]
- [x] CHK002 - Is it specified how research's allow-list and engineering's allow-list combine into the list in force? [Gap, Spec §FR-005]
- [x] CHK003 - Is the published reason list named by source, so "a reason from the published reason list" is decidable? [Completeness, Spec §FR-005]
- [x] CHK004 - Is the way the 23 registration paths are obtained at run time specified by a named command or interface? [Completeness, Spec §FR-006]
- [x] CHK005 - Is the content of the other-meaning list stated, or the file that holds it named? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK006 - Are the kind assignment rules stated well enough that two readers would give one row the same kind? [Clarity, Spec §FR-003]

## Requirement Clarity

- [x] CHK007 - Is "whole word" defined with the exact neighbouring-character rule? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the joined-prefix rule's left-boundary condition stated? [Clarity, Spec §FR-002]
- [x] CHK009 - Is "covers the matched word" for an other-meaning phrase defined (same line, span)? [Ambiguity, Spec §FR-004]
- [x] CHK010 - Is "path match" defined, including whether path rows use both word lists? [Clarity, Spec §US1, §FR-001]
- [x] CHK011 - Is the area rule for `tests` and for top-level files unambiguous? [Clarity, Spec §FR-003]

## Requirement Consistency

- [x] CHK012 - Do the reason spellings in the spec (`gated-spec`, `this-inventory`, `dated-block`, `frozen-record`, `check-name`) agree with the shared folder's README and research's allow-list? [Consistency, Spec §FR-007, Edge Cases]
- [x] CHK013 - Do the file names in Clarifications, FR-005 and the Assumptions agree with each other and with the shared folder? [Consistency]
- [x] CHK014 - Are the exit codes in Clarifications and FR-011 identical? [Consistency, Spec §FR-011]
- [x] CHK015 - Do the joined-prefix lists in FR-002 and the Baseline agree, with the difference explained? [Consistency, Spec §FR-002, Baseline]

## Acceptance Criteria Quality

- [x] CHK016 - Is the recount that SC-001 compares against written as one plain command plus words (no regex)? [Measurability, Spec §FR-010, §SC-001]
- [x] CHK017 - Is the path recount defined with the same precision as the line recount? [Measurability, Spec §SC-001]
- [x] CHK018 - Is "byte-identical output" for FR-009 tied to a stated sort order? [Measurability, Spec §FR-009]
- [x] CHK019 - Does SC-004 name the planted classes so "0 extra rows" is checkable? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK020 - Are the error cases of the allow-list (empty value, empty/unknown reason, unknown kind, duplicate, orphan `name` row) each listed? [Coverage, Spec §FR-005]
- [x] CHK021 - Is the behaviour for a missing term file or missing allow-list file specified? [Gap, Exception Flow]
- [x] CHK022 - Are holdout, binary files and multi-word lines covered? [Coverage, Edge Cases]
- [x] CHK023 - Is the behaviour defined when the registration-path command fails? [Gap, Exception Flow]

## Non-Functional Requirements

- [x] CHK024 - Is a run-time bound stated for a full-tree run? [Gap, Non-Functional]
- [x] CHK025 - Is the read-only property stated for every output option (only `--out` and the baseline file are written)? [Clarity, Spec §FR-009]
- [x] CHK026 - Is the no-regex rule stated for both the command and the documented recount? [Consistency, Spec §FR-002, §FR-010, §SC-005]

## Dependencies and Assumptions

- [x] CHK027 - Is the ownership rule (engineering never edits research's files) stated against the actual research file names? [Assumption, Clarifications]
- [x] CHK028 - Is the dependency on research accepting engineering's reasons recorded with its current state (accepted 2026-12-10)? [Dependency, Assumptions]
