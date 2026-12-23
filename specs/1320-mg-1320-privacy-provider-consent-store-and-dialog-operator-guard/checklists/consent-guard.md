# Consent Guard Requirements Quality Checklist: MG-1320

**Purpose**: Unit tests for the requirements of the consent entry-point register and preselection guard (enumeration, defaults, order and prominence, wording, review record, privacy, operator boundary)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged the requirement quality criterion met; it does not mean the work is built.

## Requirement Completeness

- [x] CHK001 Are all fields an entry must record (flows, defaults, order, prominence, wording, version, author, review) listed in one requirement? [Completeness, Spec §FR-002]
- [x] CHK002 Is every known entry point named, including where it opens from? [Completeness, Spec §Assumptions, Plan §Summary]
- [x] CHK003 Are both failure directions of the enumeration specified (unregistered call site, stale entry)? [Completeness, Spec §FR-005]
- [x] CHK004 Is the read-only listing specified, including what it prints and that it changes nothing? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 Is "default action" defined in observable terms (Enter, Escape, close, no input)? [Clarity, Spec §FR-003]
- [x] CHK006 Is "prominence" given a closed set of values and a comparison rule? [Clarity, Spec §Clarifications, §FR-004]
- [x] CHK007 Is "consent call site" defined precisely enough to decide whether a source line is one? [Clarity, Spec §Key Entities, Plan research R2]
- [x] CHK008 Is "independent" review defined (reviewer role differs from author role)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [x] CHK009 Is the preselected scope inside the consent dialog consistent with the no-preselection rule (scope default versus default action)? [Consistency, Spec §Edge Cases, §FR-003]
- [x] CHK010 Do the clarification that the read-out is not a product command and FR-008 agree? [Consistency, Spec §Clarifications, §FR-008]
- [x] CHK011 Are the diagnostic codes in the spec the same set as in the contract? [Consistency, Spec §FR-003..FR-007, Contract §Codes]

## Acceptance Criteria Quality

- [x] CHK012 Does the planted-preselection criterion name the exact entry point and require that no other entry is reported? [Measurability, Spec §FR-009, §SC-002]
- [x] CHK013 Does every defect class have its own measurable failure code? [Measurability, Spec §SC-003]
- [x] CHK014 Is the "no existing consent test changes" criterion tied to named tests? [Measurability, Spec §SC-005, Plan §Technical Context]

## Scenario Coverage

- [x] CHK015 Are command-line entry points covered by the preselection rule (explicit flag), not only window dialogs? [Coverage, Spec §User Story 2 scenario 3]
- [x] CHK016 Are the operator-run and agent-run parts separated so no agent step sets a review? [Coverage, Spec §Operator and agent parts, §FR-007]

## Edge Case Coverage

- [x] CHK017 Are a pointer-only entry, missing text version and damaged register addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK018 Are non-consent grants (for example MCP permissions) explicitly excluded from the call-site scan? [Edge Case, Gap]

## Non-Functional Requirements

- [x] CHK019 Are privacy limits on the register (no credentials, prompts, names, e-mail, paths) and zero outbound connections stated? [Privacy, Spec §FR-010]
- [x] CHK020 Is it stated that no product build or runtime reads the register? [Constraint, Spec §Clarifications]

## Dependencies & Assumptions

- [x] CHK021 Is the real-dialog check of the flows assigned to a separate GUI split rather than left implied? [Dependency, Spec §Assumptions, Plan §Splits]
- [x] CHK022 Is it stated that the feature changes no existing dialog or command behaviour? [Assumption, Spec §FR-011]

## Notes

- Items are reviewed against spec.md, plan.md, research.md and contracts/consent-entry-points.md before `/speckit-analyze`.
