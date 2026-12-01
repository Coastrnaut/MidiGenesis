# Parallel Execution Requirements Quality Checklist: MG-373 Parallel role execution

**Purpose**: Unit tests for the requirements of parallel role execution (independence, snapshots, single writer,
merge and conflicts, shared budgets, tool-loop turns). Standard depth; audience: lead reviewer before merge.
**Created**: 2026-12-01
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion satisfied; generated unchecked.

## Requirement Completeness

- [ ] CHK001 - Is "independent" defined precisely (pairwise, transitive dependencies included) and is the refusal behaviour for dependent tasks specified? [Completeness, Spec §FR-001, Clarifications]
- [ ] CHK002 - Is the content of the immutable snapshot each task reads specified (which version, which data)? [Completeness, Spec §FR-002]
- [ ] CHK003 - Are all job outcomes listed with what is stored for each? [Completeness, Spec §FR-009, data-model.md]
- [ ] CHK004 - Is the storage location of the merged draft (draft branch, never main) specified? [Completeness, Spec §FR-006, Clarifications]

## Requirement Clarity

- [ ] CHK005 - Is "overlap" defined by concrete cell categories (track and bar, track property, chord bar, plan path, whole song)? [Clarity, Spec §FR-005]
- [ ] CHK006 - Is "plan order" defined unambiguously and independent of completion order? [Clarity, Spec §FR-004, Assumptions]
- [ ] CHK007 - Are worker count limits and default quantified? [Clarity, Spec §FR-003]
- [ ] CHK008 - Are the three budget dimensions (calls, tokens, wall time) and the reservation rule (worst case before send) quantified? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK009 - Is the shared in-process budget consistent with the durable MG-485 budget (both enforced, neither multiplied)? [Consistency, Spec US2-4, Assumptions]
- [ ] CHK010 - Are conflict handling rules consistent with MG-365 (no automatic merge; conflicting work kept)? [Consistency, Spec §FR-005]
- [ ] CHK011 - Is the "tool changes are staged proposals only" rule of the owner amendment reflected? [Consistency, Spec US3]

## Acceptance Criteria Quality

- [ ] CHK012 - Is determinism measurable with an explicit comparison basis (what is excluded: generated ids and times)? [Measurability, Spec §SC-001]
- [ ] CHK013 - Are call limits specified at boundary values (1, 2, N; 0 = unlimited)? [Measurability, Spec §SC-002]
- [ ] CHK014 - Is "every tool-loop turn counted" expressed as an exact count relation? [Measurability, Spec §SC-003, §FR-008]

## Scenario and Edge Case Coverage

- [ ] CHK015 - Are worker failures and exceptions specified not to affect other tasks? [Exception Flow, Spec Edge Cases]
- [ ] CHK016 - Is cancellation behaviour across all workers specified, including what happens to finished results? [Recovery, Spec §FR-011]
- [ ] CHK017 - Is a base-version change during the batch (manual edit) addressed? [Edge Case, Spec Edge Cases]
- [ ] CHK018 - Are empty batches, oversize batches and duplicate keys covered? [Edge Case, Spec Edge Cases]
- [ ] CHK019 - Is a budget refusal mid tool-loop specified (stop, nothing more sent)? [Exception Flow, Spec US3]

## Non-Functional, Privacy and Evidence

- [ ] CHK020 - Is thread safety of the shared budget stated as a requirement? [NFR, Spec §NFR-002]
- [ ] CHK021 - Is it explicit that the executor opens no network connection and lives in the Qt-free core? [NFR, Spec §NFR-001]
- [ ] CHK022 - Is it explicit that the accepted main version never changes? [Human control, Spec §FR-006, US1-4]
- [ ] CHK023 - Does the report avoid prompt or response text (codes, keys and hashes only)? [Privacy, Gap: data-model.md digest lists fields only]
- [ ] CHK024 - Is the mock-only evidence limitation stated (no real provider)? [Evidence, Spec Non-goals]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
