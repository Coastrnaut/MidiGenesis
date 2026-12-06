# Build Requirements Quality Checklist: Originality screen as a product command

**Purpose**: Unit tests for the requirements of MG-669 (merge-gate depth; audience: the feature agent and the lead at merge)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it says nothing about the implementation.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative cases? [Completeness, Spec §User Stories]
- [x] CHK002 - Are the negative cases of the failure line (threshold or detector omitted, source label lost) each covered by a requirement? [Completeness, Spec §FR-002, §FR-003]
- [x] CHK003 - Is the content of every always-present report field specified (detector name and version, threshold value and status, source label and provenance)? [Completeness, Spec §FR-002]
- [x] CHK004 - Is the behaviour with no reference source specified for each route (engine, GUI export, CLI, MCP)? [Completeness, Spec §FR-005]
- [x] CHK005 - Are the GUI export requirements specified, including what is written when no reference source exists? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK006 - Is "overlap" defined with a formula and a rounding rule? [Clarity, Spec §FR-004]
- [x] CHK007 - Is the "documented rule" for transposed input stated in the spec, not only referenced? [Clarity, Spec §FR-006]
- [x] CHK008 - Is the fixed statement text given verbatim somewhere the tests can compare with? [Clarity, Spec §FR-007, contracts/screen.md]
- [x] CHK009 - Are "hit", "clear" and "not_screened" defined by measurable conditions? [Clarity, Spec §FR-005]
- [x] CHK010 - Are the success criteria measurable (counts, exact values, exit codes)? [Measurability, Spec §SC-001..005]

## Requirement Consistency

- [x] CHK011 - Do the threshold requirements agree with the Clarifications (0.35 `uncalibrated` until E04, caller value `caller_set`)? [Consistency, Spec §Clarifications, §FR-002]
- [x] CHK012 - Do the spec's route names and file names agree with plan.md and the contract (studio screen, score.screen, originality_screen.json, schema ids)? [Consistency]
- [x] CHK013 - Do the plan Assumptions (manifest, GUI not_screened, inline MCP notes) agree with the spec stories? [Consistency, Plan §Assumptions]

## Error and Exit-Code Semantics

- [x] CHK014 - Is each error class mapped to an existing R6-061 exit code, with no new exit code? [Consistency, Spec §US1 scenario 6, Plan §Design]
- [x] CHK015 - Is it stated that the verdict goes in `result.outcome` with exit 0 rather than a non-zero exit? [Clarity, Spec §US1]
- [x] CHK016 - Is the MCP failure behaviour (diagnostic, no report, no session change) specified? [Completeness, Spec §US2 scenario 3]

## Traceability

- [x] CHK017 - Does every acceptance scenario map to a named test (core.r6_screen, cli.r6_studio_screen, mcp.r6_screen)? [Traceability]
- [x] CHK018 - Is the evidence file for each named test identified (golden report, evidence folder)? [Traceability, Gap]

## Constraints

- [x] CHK019 - Is the Qt-free requirement for the engine report and the CLI/MCP routes stated? [Constraint, Plan §Technical Context]
- [x] CHK020 - Is the offline default (zero outbound connections, 0 USD) stated as a requirement? [Constraint, Spec §FR-012]
- [x] CHK021 - Are privacy rules stated (no directory paths in output, no credentials in evidence)? [Constraint, Spec §FR-011]
- [x] CHK022 - Is the "no `midigenesis` alias" rule stated and testable? [Constraint, Spec §FR-001, §US1 scenario 7]

## Edge Cases

- [x] CHK023 - Are short lines (< 7 notes), drum tracks, size limits and MGL seed handling addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK024 - Are duplicate and empty labels, and unapproved provenance, specified as refusals with their class? [Edge Case, Spec §FR-008]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
