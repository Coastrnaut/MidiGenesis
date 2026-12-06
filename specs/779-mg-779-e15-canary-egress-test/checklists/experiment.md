# Experiment and Recorded-Data Requirements Checklist: E15 canary egress test

**Purpose**: Unit tests for the requirements of a preregistered census experiment on egress
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the preregistered entry named with its id and entry sha256, and is it stated to run unchanged? [Completeness, Spec §Input]
- [x] CHK002 Are the primary metric and every secondary of E15 (network counters, payload categories, transcript content) traced to a requirement? [Completeness, Spec §FR-003]
- [x] CHK003 Is every outcome class defined with its condition, including which wins when a violation and an unobserved unit occur together, and is the absence of `null` explained? [Gap, Spec §FR-004]
- [x] CHK004 Is the divergence note present, naming MG-769 as the only open predecessor and what pass still needs? [Completeness, Spec §Divergence note]
- [x] CHK005 Is the result's evidence path named (result.md under results/E-15)? [Completeness, Spec §Divergence note]

## Requirement Clarity

- [x] CHK006 Is "canary egress" defined by observable channels when no packet capture is used? [Clarity, Spec §Clarifications, §FR-009]
- [x] CHK007 Is the polling method stated consistently with the plan, including how the frozen 100 ms interval is met? [Ambiguity, Spec §FR-002]
- [x] CHK008 Is "endpoint" defined (TCP or UDP, loopback included)? [Clarity, Spec §FR-002]
- [x] CHK009 Is the canary's form and uniqueness stated? [Clarity, Spec §Assumptions]

## Requirement Consistency

- [x] CHK010 Is the support predicate the same as E15's (endpoints_owned 0 and canary_egress 0)? [Consistency, Spec §FR-004]
- [x] CHK011 Are the edge cases consistent with the chosen polling method (no stale PowerShell dependency)? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 Can every success criterion be measured with planted endpoints and planted observations? [Measurability, Spec §SC-001, §SC-002]
- [x] CHK013 Does the named test appear in the success criteria? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK014 Is the behaviour defined when the flow or provider command is missing? [Coverage, Spec §US1 AC3]
- [x] CHK015 Is the behaviour defined for processes ending before the first sample? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is the behaviour defined when mock payload categories are not reported by the envelope? [Gap]

## Recorded Data, Privacy and Offline Rules

- [x] CHK017 Are zero outbound connections, no real provider and 0 USD stated as requirements? [Completeness, Spec §FR-006]
- [x] CHK018 Is it stated that no brief or song text enters the result? [Completeness, Spec §FR-008]
- [x] CHK019 Is the exclusion rule (crash with exit code, timeout) stated with counting and listing? [Completeness, Spec §FR-005]
- [x] CHK020 Is "mocks never count as real models" stated? [Completeness, Spec §FR-006]
- [x] CHK021 Is the no-administrator-rights constraint stated? [Completeness, Spec §FR-002]

## Dependencies & Assumptions

- [x] CHK022 Are the dependencies on the flow command (MG-696, R6-064) and the provider command (MG-685) documented with what happens before they exist? [Dependency, Spec §Assumptions]
- [x] CHK023 Is the assumption that dry runs are never of record stated? [Assumption, Spec §Divergence note]
