# Spend Views Requirements Checklist: What the operator sees of spend (MG-1338)

**Purpose**: Unit tests for the requirements of the operator spend views (built-AC aliasing, duplicate rule, held
reservation fields and resolution, ring attribution, per-song denominators and latency, privacy and offline, old route,
read-only)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality item met; it does not mean anything is built.

## Requirement Completeness

- [ ] CHK001 Does the spec name the existing file and checks that already meet AC-1 and AC-5, and state that they are not changed? [Completeness, Spec §Already built, §FR-001]
- [ ] CHK002 Are all fields of a held reservation listed (id, date, amount, role, provider, resolution) with what each holds when missing? [Completeness, Spec §FR-004]
- [ ] CHK003 Is every resolution state defined with the operator step it points to? [Completeness, Spec §FR-005]
- [ ] CHK004 Are the per-song figures (per attempted, per accepted, latency of attempts and of songs) all defined with their denominators? [Completeness, Spec §FR-007]

## Requirement Clarity

- [ ] CHK005 Is the duplicate rule precise about what folds (letter case, outer spaces) and what does not (inner differences)? [Clarity, Spec §FR-002, Edge Cases]
- [ ] CHK006 Is "local compute" defined so a reader can tell which attempts it covers? [Clarity, Spec §Assumptions, §FR-008]
- [ ] CHK007 Is the percentile rule stated so two readers compute the same median and 90th percentile? [Clarity, Spec §Clarifications, §FR-013]
- [ ] CHK008 Is the rule that attributes held share requests to the key ring stated, with what happens to the remainder in both directions? [Clarity, Spec §FR-006, §FR-013]

## Requirement Consistency

- [ ] CHK009 Is the reading of AC-5's "unknown costs marked upper bounds" consistent with MG-3080's passed rule (upper bound only with a ceiling)? [Consistency, Spec §US1, §Already built]
- [ ] CHK010 Are amount units consistent across the views (micro-USD for held amounts, MG-1376's figures for songs) with no second pricing? [Consistency, Spec §FR-009]
- [ ] CHK011 Does the "accepted" definition match MG-1376's, so the two views never disagree on a count? [Consistency, Spec §Assumptions]

## Scenario and Edge Case Coverage

- [ ] CHK012 Are the zero-accepted, missing end time and unknown cost cases defined with a result other than 0? [Edge Case, Spec §Edge Cases]
- [ ] CHK013 Is an unreadable spend file line covered (counted and named, not skipped)? [Edge Case, Spec §Edge Cases]
- [ ] CHK014 Is a missing or unreadable key-ring ledger covered without losing the share lists? [Edge Case, Spec §Edge Cases]
- [ ] CHK015 Is a held request whose journal already holds the result distinguished from a plainly held one? [Coverage, Spec §FR-005, Edge Cases]

## Non-Functional, Privacy and Safety

- [ ] CHK016 Is it explicit that the views never change, merge or remove a budget, a spend file, a journal or the ring ledger? [Safety, Spec §FR-003, §FR-011]
- [ ] CHK017 Is it explicit that no view contacts a provider, reserves, sends, resends or switches a provider or key? [Safety, Spec §FR-011]
- [ ] CHK018 Is the list of what the views must never print (prompt, answer, key, credential, e-mail, path) explicit? [Privacy, Spec §FR-010]
- [ ] CHK019 Is the old route defined for files written before this feature (no dates, no end times)? [Compatibility, Spec §FR-012]
- [ ] CHK020 Is the exit status of the changed views stated so existing callers are not broken? [Compatibility, Spec §FR-013, Gap]

## Acceptance Criteria Quality

- [ ] CHK021 Does each of the five ledger acceptance items map to a story, a requirement and a planted failure? [Traceability, Spec §Traceability, §SC-002]
- [ ] CHK022 Is the operator-run part separated from the agent-doable part, with no live call planned? [Scope, Spec §Who does what]
- [ ] CHK023 Is the dependency of AC-2 on MG-1376 (and of AC-4 on MG-1336's journal reader) stated with what happens before they land? [Dependency, Gap]

## Notes

- `/speckit-implement` reads checklist state but does not change the markers.
