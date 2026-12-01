# Transport Requirements Quality Checklist: MG-512 Transport state

**Purpose**: Reviewer-owned audit of the quality of the transport requirements (ownership, seek/pause/stop, regressions, offline, human control, keyboard, evidence)
**Created**: 2026-11-30
**Feature**: [spec.md](../spec.md)

**Ownership note**: `[x]` means the reviewer judged that a requirements-quality criterion is satisfied. It does not mean the implementation is complete. Items are generated unchecked for the lead's review. Defaults: standard depth, reviewer audience.

## Requirement Completeness

- [x] CHK001 Are all current player users (main transport, instrument preview, workbench candidate and current-piece audition) named as transport owners? [Completeness, Spec §FR-001, Plan §Rewiring]
- [x] CHK002 Is the notification to a preempted owner specified, including whether exactly one notice is sent per replacement? [Completeness, Spec §FR-003, Clarifications]
- [x] CHK003 Are the requirements for a render failure during a claim defined separately from a refusal due to empty material? [Completeness, Spec §Edge Cases]
- [x] CHK004 Is the visible status (header/status bar) required to name the current owner and state? [Completeness, Spec §FR-007]

## Requirement Clarity

- [x] CHK005 Is "consistent seek/pause/stop" defined by explicit rules (clamping, end-of-material behaviour, stop position)? [Clarity, Spec §FR-004, Data model]
- [x] CHK006 Is "stale" defined, with the events that make each owner's material stale? [Clarity, Spec §FR-005, US3]
- [x] CHK007 Is the content key's role (dedupe compared with provenance) unambiguous? [Ambiguity, Spec §Key Entities]

## Requirement Consistency

- [x] CHK008 Do the stop semantics (return to 0) agree between the spec clarification, the data model and the existing MG-099 player behaviour? [Consistency]
- [x] CHK009 Is main-Play behaviour with a paused non-song owner consistent between US1 scenario 2 and the clarifications? [Consistency, Spec §US1]

## Acceptance Criteria Quality

- [x] CHK010 Is SC-001 measurable over a stated set of transitions (4 × 4 owner pairs)? [Measurability, Spec §SC-001]
- [x] CHK011 Is "nothing keeps sounding" expressed as a measurable silent-output criterion? [Measurability, Spec §SC-003]

## Scenario and Edge Case Coverage

- [x] CHK012 Are release by a non-owner, a negative seek and an inverted loop covered? [Coverage, Spec §Edge Cases]
- [x] CHK013 Is the backend-change scenario (invalidate every owner) covered for a paused owner as well as a playing one? [Coverage, Spec §US3]
- [x] CHK014 Are the requirements for a missing audio device stated without claiming real speaker output? [Coverage, Assumption]

## Non-Functional, Human Control and Accessibility

- [x] CHK015 Are the existing keyboard shortcuts (Space, Period) required to keep their meaning? [Coverage, Spec §FR-008]
- [x] CHK016 Is it stated that the transport makes no network request and writes no document/workspace data? [Gap, Plan §Constitution Check]
- [x] CHK017 Is it stated that a transport state change can never mutate the document (human control over the music)? [Consistency, Clarifications]

## Dependencies, Assumptions and Evidence

- [x] CHK018 Is the MG-511 divergence recorded together with the reason? [Dependency, Spec header]
- [x] CHK019 Is the evidence split between automated logical playback and owner-pending speaker checks stated? [Assumption, Spec §Assumptions]
- [x] CHK020 Is the Qt-free test obligation (core preset) traceable to a requirement? [Traceability, Spec §FR-006]

## Notes

- `/speckit-implement` reads checklist state but never changes the markers.
- Lead review 2026-11-30 (lead session, independent of the implementing agent; not a human or owner approval): all items judged satisfied; single transport ownership, exact tempo map fixture, visible fallback, undoable program change and export-vs-preview mixer semantics cross-checked against tests.
