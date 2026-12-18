# Requirements Quality Checklist: MG-3703 all-metrics batch table

**Purpose**: Unit tests for the requirements of `studio metrics batch` (determinism, equivalence with `analyze --all`,
failure rows, CLI contract, privacy)
**Created**: 2026-12-18
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contracts/cli.md](../contracts/cli.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.
Reviewed by the feature agent under the standing autonomy rule (CLAUDE.md, Spec Kit section).

## Requirement Completeness

- [x] CHK001 - Are the table's columns and their order fully specified, including the identity columns and both metric blocks? [Completeness, Spec §FR-003]
- [x] CHK002 - Is the LIST format specified (comments, blank lines, tab field, CRLF, relative-path base)? [Completeness, Spec §FR-002]
- [x] CHK003 - Is the MAP format and its matching rule against LIST entries specified? [Completeness, Spec §FR-008]
- [x] CHK004 - Are all exit codes and the summary fields listed? [Completeness, Spec §FR-012, contracts/cli.md]
- [x] CHK005 - Is what the scorer digest covers stated (schema, source commit, engine version, registry ids/family/kind)? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK006 - Is "equal to analyze --all" defined at the level of the written number text, not only numeric closeness? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the mapped-row rule tied to the exact `--melody-track` behaviour, including which metrics are replaced? [Clarity, Spec Clarifications]
- [x] CHK008 - Is every possible status cell text enumerated (`known`, unknown explanation, `not scored`)? [Clarity, Spec §FR-005]
- [x] CHK009 - Are row failure reasons named (`io`, `parse`, `melody-track`)? [Clarity, Spec §FR-006]

## Requirement Consistency

- [x] CHK010 - Do the exit codes in the spec and the contract agree? [Consistency, Spec §FR-012, contracts/cli.md]
- [x] CHK011 - Do the empty-sha256 rule for unreadable files (User Story 2) and FR-006 agree? [Consistency]
- [x] CHK012 - Is the all-failed case consistent between the clarification (exit 0) and FR-012? [Consistency]

## Acceptance Criteria Quality

- [x] CHK013 - Is determinism measurable as byte equality across reruns and across `--jobs` values? [Measurability, Spec §SC-002]
- [x] CHK014 - Is the speed requirement measurable (100 files, both job counts, against the per-file loop, not slower)? [Measurability, Spec §SC-003]
- [x] CHK015 - Is "no metric value changes" tied to existing tests and golden hashes passing unchanged? [Measurability, Spec §SC-005]

## Scenario and Edge Case Coverage

- [x] CHK016 - Are empty list, duplicate entry, existing output, missing `--all` and bad `--jobs` covered? [Coverage, Spec Edge Cases]
- [x] CHK017 - Is behaviour defined for cell text holding tabs or line breaks? [Edge Case, Spec Edge Cases]
- [x] CHK018 - Is the interrupted-run case (no partial table) defined? [Recovery, Spec §FR-011]
- [x] CHK019 - Are non-MIDI song files addressed? [Coverage, Spec Edge Cases]

## Non-Functional, Privacy and Dependencies

- [x] CHK020 - Is the offline rule stated? [Non-Functional, Spec §FR-015]
- [x] CHK021 - Is it stated that the table records entries as written, so no resolved personal path enters it? [Privacy, Spec §FR-003, plan Constitution VII]
- [x] CHK022 - Is the Qt-free core placement stated as a requirement? [Constraint, Spec §FR-013]
- [x] CHK023 - Are the title-versus-file scope and the lead-map naming assumption documented? [Assumption, Spec Assumptions]
- [x] CHK024 - Is the "diagnostic, not quality" interpretation required in the output? [Honesty, Spec §FR-012]

## Notes

- Fixed during review: FR-002 now names CRLF handling and same-file entries with different text; Edge Cases name the
  `--jobs` range refusal (CHK002, CHK016).
