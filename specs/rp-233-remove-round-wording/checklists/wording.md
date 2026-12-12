# Wording Checklist: Remove round wording from research living docs

**Purpose**: Unit tests for the requirements of wave 4 (scope, preservation, measurement, proposals)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the work is done.
Reviewed by the lane C research writer at the reviewer's request (brief: "Tick or fix every checklist item").

## Requirement Completeness

- [x] CHK001 - Are the eligibility rules for an editable file stated in full (location, origin/main presence, allow-list, registration, frozen/dated/hash-pinned, code reader, markers)? [Completeness, Spec §FR-001]
- [x] CHK002 - Are the excluded file kinds (run reports, generator output, steering records) named with reasons? [Completeness, Spec §Clarifications, Plan §Wave 4 file set]
- [x] CHK003 - Are all deliverables of the seven items named (wave record, rename list, history-area list, CLAUDE.md draft, status)? [Completeness, Spec §FR-005..FR-009]
- [x] CHK004 - Is the mirror branch requirement (from origin/main, own worktree, no push) stated? [Completeness, Spec §FR-008]

## Requirement Clarity

- [x] CHK005 - Is "live line" defined by an exact, reproducible rule? [Clarity, Spec §Key Entities]
- [x] CHK006 - Is the replacement vocabulary given as a fixed mapping rather than "plain terms"? [Clarity, Spec §FR-003]
- [x] CHK007 - Is "reader count" defined with the search used and its exclusions? [Clarity, Spec §FR-005]
- [x] CHK008 - Is the status vocabulary for status.md fixed? [Clarity, Spec §FR-009]

## Requirement Consistency

- [x] CHK009 - Do FR-002 (same line count) and FR-004 (tokens unchanged) agree with the "stays inside its line" rule of waves 1-3? [Consistency, Spec §FR-002, §FR-004]
- [x] CHK010 - Is the no-rename rule (FR-005) consistent with RP-234/RP-237 being proposals only? [Consistency, Spec §FR-005]
- [x] CHK011 - Do the clarification on dated notes and the edge case on dated blocks agree? [Consistency, Spec §Edge Cases]

## Acceptance Criteria Quality

- [x] CHK012 - Is each success criterion a count or a zero-diff check? [Measurability, Spec §SC-001..SC-005]
- [x] CHK013 - Are before/after counts required per file and in total, on both branches? [Measurability, Spec §FR-007]

## Scenario and Edge Case Coverage

- [x] CHK014 - Are other meanings of "round" (round-trip, review round) addressed? [Edge Case, Spec §Edge Cases]
- [x] CHK015 - Is the case of a line whose only hits are ids or paths addressed? [Edge Case, Spec §Edge Cases, §Assumptions]
- [x] CHK016 - Is the case of a file present only on research/paper addressed? [Edge Case, Spec §Edge Cases]

## Non-Functional, Safety and Dependencies

- [x] CHK017 - Are the forbidden paths (code, ledger, allow-lists, ratchet, steer.md, codex files, owner folder, holdout) listed? [Coverage, Spec §FR-010]
- [x] CHK018 - Is the assumption that the emulation matches the C++ check stated with its limit (name rows by blanking)? [Assumption, Spec §Assumptions]
- [x] CHK019 - Is the owner basis for the work quoted with time and source? [Traceability, Spec §Input]
- [x] CHK020 - Is the CLAUDE.md rule (draft only, no edit) stated where RP-236 is scoped? [Coverage, Spec §FR-006]

## Notes

- CHK007 and CHK008 failed on first read (reader count search and status vocabulary were only in research.md and
  data-model.md); FR-005 and FR-009 were fixed, then ticked.
