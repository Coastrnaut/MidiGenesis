# CLI Requirements Quality Checklist: MG-3742 export control warnings

**Purpose**: Unit tests for the requirements of the export summary, --strict-warnings and chart lint
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [ ] CHK001 - Is the exact list of codes that count as unplayed authored controls stated? [Completeness, Spec §Clarifications]
- [ ] CHK002 - Is the exact text of the summary line, including per-code counts and their order, specified? [Completeness, Spec §FR-001]
- [ ] CHK003 - Is what counts in `warnings=` defined (warnings, notes, tolerated errors)? [Completeness, Spec §Clarifications]
- [ ] CHK004 - Are the lint's text and JSON outputs both specified, including the schema name? [Completeness, Spec §FR-004]

## Requirement Clarity

- [ ] CHK005 - Is it unambiguous whether `--strict-warnings` writes the MIDI or the sidecar before refusing? [Clarity, Spec §FR-003]
- [ ] CHK006 - Are all exit codes of the export and the lint stated with their conditions? [Clarity, Contract cli.md]
- [ ] CHK007 - Is the order of lint findings defined so outputs are deterministic? [Clarity, Data model]

## Requirement Consistency

- [ ] CHK008 - Do the export count and the lint count come from the same definition, so they cannot differ? [Consistency, Spec §FR-004]
- [ ] CHK009 - Is the `--reader-check` behaviour consistent between the Clarifications, the edge cases and the contract? [Consistency]

## Acceptance Criteria Quality

- [ ] CHK010 - Are AC-1..AC-3 of the ledger each mapped to a measurable success criterion? [Acceptance, Spec §SC-001..003]
- [ ] CHK011 - Is byte-identity of the MIDI with and without the new flags stated as measurable? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK012 - Are refused charts, missing files and a missing dialect covered with exit codes? [Coverage, Spec §Edge Cases]
- [ ] CHK013 - Is the interaction of `--strict-warnings` with `--legacy-reader` defined? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 - Is the clean-chart case (no warnings) defined for the export, strict mode and the lint? [Coverage, Spec §User Stories]

## Dependencies, Assumptions, Constraints

- [ ] CHK015 - Is the use of planted fixtures only (no delivered songs or titles) stated? [Assumption, Spec §Background]
- [ ] CHK016 - Is the named test (`cli.chart_control_warnings`) given? [Traceability, Spec §Assumptions]
- [ ] CHK017 - Is it stated that the MCP export is unchanged by this feature? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
