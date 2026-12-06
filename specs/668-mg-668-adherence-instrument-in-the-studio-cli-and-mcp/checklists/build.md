# Build Requirements Quality Checklist: Adherence instrument in the studio CLI and MCP

**Purpose**: Merge-gate review of the requirements (completeness, clarity, consistency, exit codes, traceability,
constraints) for MG-668 (R6-007)
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 - Does every user story have Given/When/Then acceptance scenarios, including negative ones? [Completeness, Spec §User Stories]
- [x] CHK002 - Is each of the four planted mismatch kinds (tempo, key, section count, chord) covered by its own acceptance scenario? [Completeness, Spec §US1, §US3]
- [x] CHK003 - Are the fields compared for plan vs brief and for score vs plan listed exhaustively? [Completeness, Spec §FR-003]
- [x] CHK004 - Are the accepted brief formats named, and is the behaviour without a brief defined? [Completeness, Spec §FR-002, Edge Cases]
- [x] CHK005 - Is the behaviour defined for a score without a chord map and for drum or unpitched tracks? [Coverage, Spec §Edge Cases]
- [x] CHK006 - Is the behaviour for modal plan keys (not major or minor) defined? [Coverage, Spec §Edge Cases]
- [x] CHK007 - Is the MCP behaviour without `plan` (backward compatibility) and with conflicting inputs specified? [Completeness, Spec §US2, §FR-010]

## Requirement Clarity

- [x] CHK008 - Is every tolerance quantified per field (tempo, metre, key, length, sections, chords)? [Clarity, Spec §FR-004]
- [x] CHK009 - Is the meaning of "tempo exact" reconciled with the 0.5 BPM rule without contradiction? [Clarity, Spec §Clarifications]
- [x] CHK010 - Is "margin" defined with sign convention and unit for each field? [Clarity, Spec §FR-003, contracts]
- [x] CHK011 - Is "chord fit" defined with measurable quantities and a stated threshold status? [Clarity, Spec §FR-007]
- [x] CHK012 - Is `result.outcome` defined (values and which fields count)? [Clarity, Spec §FR-009]
- [x] CHK013 - Are "realised key" and "shipped" defined as distinct report entries with the evidence each uses? [Clarity, Spec §FR-005, §FR-006]

## Requirement Consistency

- [x] CHK014 - Do the requirements agree with every recorded clarification (tolerances, key evidence, no change to wrapped checks, tool budget, offline)? [Consistency, Spec §Clarifications]
- [x] CHK015 - Is the MCP tool-count statement consistent between the clarification, FR-010 and SC-005? [Consistency, Conflict]
- [x] CHK016 - Do plan Assumptions (seed-independent chord map, section-name folding, length rounding) agree with spec Assumptions and edge cases? [Consistency, Plan §Assumptions]
- [x] CHK017 - Is chord fit's role in the outcome stated the same way in spec and plan? [Consistency, Spec §FR-007, Plan §Design 5]

## Error and Exit-Code Semantics

- [x] CHK018 - Is every error case mapped to an exit code of the R6-061 table with a named error code and no new code? [Completeness, Spec §FR-012]
- [x] CHK019 - Is it stated that a failing verdict is exit 0 with `result.outcome`, never an error exit? [Clarity, Spec §FR-009]
- [x] CHK020 - Are conflicting song options (`--score` with `--project`/`--input`) specified as a usage error? [Edge Case, Spec §Edge Cases, §FR-012]

## Traceability

- [x] CHK021 - Does every acceptance scenario map to one of the three named tests? [Traceability, Spec §US Independent Test]
- [x] CHK022 - Are the evidence files (golden reports, test logs under `.autonomy/evidence/MG-668/`) named? [Traceability, Plan §Constitution V]
- [x] CHK023 - Is the contract file with per-field tolerances named and its location stated? [Traceability, Spec §FR-004]

## Constraints

- [x] CHK024 - Is the Qt-free boundary stated for all new code (core, cli, mcp)? [Constraint, Plan §Technical Context]
- [x] CHK025 - Are offline default, zero outbound connections and 0 USD stated? [Constraint, Spec §FR-011, §Clarifications]
- [x] CHK026 - Are privacy rules for outputs (no paths, file name and sha256 only, no credentials) stated? [Constraint, Spec §FR-011]
- [x] CHK027 - Is the "no `midigenesis` alias" rule stated? [Constraint, Spec §FR-001]
- [x] CHK028 - Is the prohibition on a new key estimator or changed wrapped checks stated as a requirement? [Constraint, Spec §FR-008]

## Notes

- Evaluated in the step 4.1 review before /speckit-tasks; `/speckit-implement` reads but does not change markers.
