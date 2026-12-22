# History Erase Requirements Checklist: MG-1298

**Purpose**: Unit tests for the requirements of the prompt history erase beyond ASCII (privacy completeness, preview and stale refusal, music unchanged, older workspaces, plant)
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean implementation is done.

## Requirement Completeness

- [x] CHK001 - Are the letter ranges covered by the wider letter-case rule stated, and the scripts left out named? [Completeness, Spec §Clarifications, FR-001]
- [x] CHK002 - Are all fields of a history entry that the search covers listed? [Completeness, Spec §FR-001]
- [x] CHK003 - Is the content of the preview (per entry and totals) fully specified? [Completeness, Spec §FR-002]
- [x] CHK004 - Are all refusal cases of the erase listed with what is written in each (nothing)? [Completeness, Spec §FR-004]

## Requirement Clarity

- [x] CHK005 - Is "duplicate history entry" defined precisely? [Clarity, Spec §Assumptions]
- [x] CHK006 - Is "the history changed since the preview" defined by a precise test? [Clarity, Spec §Clarifications]
- [x] CHK007 - Is the one-letter-to-two-letters case (ß/SS) decided explicitly? [Clarity, Spec §User Story 1]

## Requirement Consistency

- [x] CHK008 - Is the wider rule required to keep every MG-450 ASCII match (no lost results)? [Consistency, Spec §FR-001, FR-008]
- [x] CHK009 - Are the erase notice requirements consistent with MG-450's notice (copies in drafts, backups, archives)? [Consistency, Spec §User Story 2]

## Privacy erase completeness

- [x] CHK010 - Is the erase required to cover every matching entry, duplicates included, and to be all or nothing? [Spec §FR-003, FR-004]
- [x] CHK011 - Is the limit of the rule (precomposed vs decomposed spellings) disclosed to the person? [Spec §Edge Cases]
- [x] CHK012 - Is the handling of unreadable entries (not searched, listed, not erased by search) specified? [Spec §Edge Cases, FR-002]
- [x] CHK013 - Is it specified that preview excerpts are shown only and never logged or stored again? [Spec §Clarifications]

## Music unchanged

- [x] CHK014 - Is "workspace note events" defined so the before/after comparison is objective? [Measurability, Spec §Assumptions, SC-003]
- [x] CHK015 - Are all record kinds that must stay unchanged named? [Coverage, Spec §FR-005]

## Older workspaces and offline

- [x] CHK016 - Is the behavior for workspaces written before this feature stated (no migration, same rules)? [Coverage, Spec §Edge Cases]
- [x] CHK017 - Is the no-provider, no-network rule stated for search, preview and erase? [Spec §FR-006]

## Plant and acceptance

- [x] CHK018 - Is the ASCII-only plant described concretely (what it misses, how detection is judged)? [Spec §User Story 4, FR-007]
- [x] CHK019 - Is the mismatch between the ledger artifact name and the acceptance text recorded with the choice made? [Traceability, Spec §Name note]
- [x] CHK020 - Is the performance bound quantified with a size and a time? [Measurability, Spec §SC-005]
- [x] CHK021 - Is the studio window part marked as a GUI split rather than planned here? [Scope, Spec §Assumptions]

## Notes

- `/speckit-implement` reads checklist state but does not change markers.
