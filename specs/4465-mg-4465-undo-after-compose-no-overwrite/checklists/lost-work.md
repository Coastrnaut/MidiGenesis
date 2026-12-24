# Lost-work checklist: which song owns the file after Undo (MG-4465)

**Purpose**: unit tests for the requirements of file ownership across a composer session's first approval
**Created**: 2026-12-24
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer found the requirement well written; it says nothing about the code.

## Requirement Completeness

- [x] CHK001 - Is the point in Undo where the file stops belonging defined precisely (the session's first approval only)? [Completeness, Spec §FR-001, Key Entities] (reader a718, 2026-12-24: right)
- [x] CHK002 - Are all ways of saving that must ask (Save, the close question, File > New, MG-4349) listed? [Completeness, Spec §FR-002] (reader a718, 2026-12-24: right)
- [x] CHK003 - Is it stated which files may never change without a choice (both songs' files)? [Completeness, Spec §FR-004, SC-001] (reader a718, 2026-12-24: right)
- [x] CHK004 - Is the fate of the boundary under the history's byte cap stated? [Completeness, Spec §Clarifications] (reader a718, 2026-12-24: right)

## Requirement Clarity

- [x] CHK005 - Is "crosses" defined for both directions and for several steps at once? [Clarity, Spec §FR-002, Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK006 - Is "suggesting no name" stated for both files? [Clarity, Spec §FR-002, User paths] (reader a718, 2026-12-24: right)

## Requirement Consistency

- [x] CHK007 - Do FR-002 and FR-007 agree with MG-4457 FR-003 (no file returns by itself)? [Consistency, Spec §FR-007, Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK008 - Does keeping the session song the same song for marks (MG-4303) agree with dropping its file? [Consistency, Spec §Words] (reader a718, 2026-12-24: right)
- [x] CHK009 - Does the song-folder statement agree with the gap text (path not used there)? [Consistency, Spec §FR-005, The gap] (reader a718, 2026-12-24: right)

## Scenario and Edge Case Coverage

- [x] CHK010 - Are a session from the open song's plan, a second session and a still-running session covered? [Coverage, Spec §Edge Cases] (reader a718, 2026-12-24: right)
- [x] CHK011 - Are cancel, a third file and closing covered as endings? [Recovery, Spec §US1-3, SC-001] (reader a718, 2026-12-24: right)
- [x] CHK012 - Is the reopen case (boundary not stored) covered? [Coverage, Spec §Clarifications] (reader a718, 2026-12-24: right)

## Non-functional

- [x] CHK013 - Is it stated that no question, note, AI request or session stop is added? [Spec §FR-006, FR-007] (reader a718, 2026-12-24: right)

## User paths (B13.6)

- [x] CHK014 - Does the user path run the real window offscreen with the offline engine, with a NOT control and a KILL step? [Traceability, Spec §User paths] (reader a718, 2026-12-24: right)
- [x] CHK015 - Does each FR and SC name its test and planted fault? [Traceability, Spec §Tests and planted faults] (reader a718, 2026-12-24: right)

## Dependencies and promise texts

- [x] CHK016 - Are the promise texts for converge listed with their test? [Traceability, Spec §Assumptions] (reader a718, 2026-12-24: right)
- [x] CHK017 - Which public page names this behaviour, and does it change with this feature? [Gap] (reader a718, 2026-12-24: right)

## Notes

- `/speckit-implement` reads these markers and does not change them.
