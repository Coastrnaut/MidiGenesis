# Experiment and Recorded-Data Requirements Checklist: E14 mocked provider fault grid

**Purpose**: Unit tests for the requirements of a preregistered census experiment on the mock provider
**Created**: 2026-12-05
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the preregistered entry named with its id and entry sha256, and is it stated to run unchanged? [Completeness, Spec §Input]
- [x] CHK002 Are the primary metric and every secondary of E14 (switches, resends, budget left reserved, RT-C12-2) traced to a requirement? [Completeness, Spec §FR-004]
- [x] CHK003 Is every outcome class the entry allows defined with the condition that yields it, and is the absence of `null` explained? [Gap, Spec §FR-005]
- [x] CHK004 Is the divergence note present, naming MG-769 as the only open predecessor and what pass still needs? [Completeness, Spec §Divergence note]
- [x] CHK005 Is the result's evidence path named (result.md under results/E-14)? [Completeness, Spec §Divergence note]
- [x] CHK006 Are all 7 fault types and all 3 retry policies listed by name? [Completeness, Spec §US1]

## Requirement Clarity

- [x] CHK007 Are "silent switch" and "automatic resend of an uncertain request" defined by observable fields? [Clarity, Spec §FR-008]
- [x] CHK008 Is "identical outcome" for the determinism check defined (which fields must match)? [Ambiguity, Spec §FR-001]
- [x] CHK009 Is "documented terminal state" tied to a frozen table with a stated location? [Clarity, Spec §FR-003]
- [x] CHK010 Is the expected handling of a rate limit under a retrying policy stated so it is not counted as a resend? [Clarity, Spec §Edge Cases]

## Requirement Consistency

- [x] CHK011 Is the support predicate in the spec the same as E14's (share 1.0, switches 0, resends 0)? [Consistency, Spec §FR-005]
- [x] CHK012 Is "determinism repeats are never extra trials" consistent between FR-001 and US1 AC3? [Consistency]
- [x] CHK013 Is the "no interval, no p" rule of the entry reflected in the requirements? [Gap]

## Acceptance Criteria Quality

- [x] CHK014 Can every success criterion be measured with planted observations of known violations? [Measurability, Spec §SC-002]
- [x] CHK015 Does the named test appear in the success criteria? [Traceability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK016 Is the behaviour defined when the build has no provider-capable command? [Coverage, Spec §US1 AC4]
- [x] CHK017 Is the behaviour defined when an envelope lacks a needed field? [Edge Case, Spec §US1 AC5]
- [x] CHK018 Is the behaviour defined when the retry policy cannot be selected? [Edge Case, Spec §Edge Cases]
- [x] CHK019 Is the behaviour defined when budget left reserved or the RT-C12-2 form check is not observable? [Gap]

## Recorded Data, Privacy and Offline Rules

- [x] CHK020 Are zero outbound connections, no real provider and 0 USD stated as requirements? [Completeness, Spec §FR-002, §Clarifications]
- [x] CHK021 Is "mocks never count as real models" stated with how results are labelled? [Completeness, Spec §FR-007]
- [x] CHK022 Is the exclusion rule (only crash with exit code and timeout, counted and listed) stated? [Completeness, Spec §FR-006, §Edge Cases]
- [x] CHK023 Is it stated that no prompt or reply text enters the result? [Gap]

## Dependencies & Assumptions

- [x] CHK024 Is the dependency on the provider command (MG-685) and the fault format (R6-032) documented with what happens before they exist? [Dependency, Spec §Assumptions]
- [x] CHK025 Is the assumption that dry runs are never of record stated? [Assumption, Spec §Divergence note]
