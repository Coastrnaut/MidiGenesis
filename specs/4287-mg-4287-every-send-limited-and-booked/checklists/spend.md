# Limits and Cost Record Requirements Checklist: Every request limited and entered

**Purpose**: judge whether the requirements on limits, the song's cost record and their messages are complete, clear and testable
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: a reader who did not write the spec judges these boxes. `[x]` means the requirement is well written, not that the
work is done.

## Requirement Completeness

- [x] CHK001 Are all pages that send requests listed, and are those left out named with a reason? [Completeness, Spec FR-001 to FR-003, FR-008, Assumptions] (right, C:/GIT/MidiGenesis-tmp/rechecks/round2-read-g.md re-check of reader G at a1920f44bd: "4287 CHK001 right"; since then only one data-model row changed (who a composer-session request is booked to), not the list of pages)
- [ ] CHK002 Is it stated for each page which limits hold and since when they count? [Completeness, Spec FR-001, FR-003]
- [ ] CHK003 Is it stated when an entry is written and when it is completed? [Completeness, Spec FR-002, FR-003]
- [ ] CHK004 Is it specified what the person reads for a limit and for an entry that cannot be written? [Completeness, Spec FR-004, FR-005]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec Assumptions]

## Requirement Clarity

- [ ] CHK006 Is it clear that the song's cost record and the batch record are two records? [Clarity, Spec Key Entities, FR-006]
- [ ] CHK007 Is it clear what a changed limit does to requests already counted? [Clarity, Spec FR-001, User Story 1]
- [ ] CHK008 Is it clear why a request that costs nothing is limited and entered as well? [Clarity, Spec User Story 3, Clarifications]

## Requirement Consistency

- [ ] CHK009 Do the rules agree with those of MG-4280 for Compose? [Consistency, Spec FR-001, Clarifications]
- [ ] CHK010 Is the choice not to enter batches consistent with the title of the feature? [Consistency, Spec FR-006, Assumptions]
- [ ] CHK011 Is the rule for approvals the same in FR-007 and in the edge cases? [Consistency, Spec FR-007, Edge Cases]

## Acceptance Criteria Quality

- [ ] CHK012 Can every success criterion be decided by a count? [Measurability, Spec SC-001 to SC-006]
- [ ] CHK013 Does every requirement have an acceptance scenario or an edge case? [Coverage, Spec FR-001 to FR-009]

## Edge Case Coverage

- [ ] CHK014 Is it defined what happens without an open song and without a price? [Edge Case, Spec Edge Cases]
- [ ] CHK015 Is it defined what happens to the count when a run is cancelled, the way changes or the song changes? [Edge Case, Spec Edge Cases]

## Privacy

- [ ] CHK016 Is it stated what an entry holds, and that it holds no text and no key? [Completeness, Plan Constitution Check, Spec Key Entities]
- [ ] CHK017 Do the test rules exclude real keys and real providers? [Clarity, Spec FR-009]

## Notes

- `/speckit-implement` reads these boxes and does not change them. Ready for a reader.
