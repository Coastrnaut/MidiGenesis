# Importer Requirements Quality Checklist: sections, title, names, trailing bar

**Purpose**: Unit tests for the MG-3729 requirements
**Created**: 2026-12-19
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means the reviewer judged the requirement-quality criterion met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the ordering of markers from several tracks defined? [Completeness, Spec §FR-001]
- [x] CHK002 Is the snapping rule for a marker off a bar line defined, including ties? [Completeness, Spec §FR-002]
- [ ] CHK003 Is the rule for a marker whose bar line a note crosses defined (the start stays; where the note goes)? [Completeness, Spec §FR-003]
- [x] CHK004 Are names for leading bars, split segments and empty marker names defined? [Completeness, Spec §FR-004, Edge Cases]
- [x] CHK005 Is the LANE `name=` syntax given with its limits and refusals? [Completeness, Spec §FR-008, contracts/chart-lane-name.md]
- [x] CHK006 Is it defined which track names count as kept and which as dropped? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 Is "four quarter notes" tied to a tick count for any PPQ? [Clarity, Spec §FR-011, research R3]
- [x] CHK008 Is the title source (track 0, first non-empty name) and its cleaning stated exactly? [Clarity, Spec §FR-007]
- [x] CHK009 Is it clear when `name=` is written (differs from the dialect name) and on which lane? [Clarity, Spec §FR-009, Clarifications]

## Requirement Consistency

- [ ] CHK010 Is the relaxed TAKE end rule limited to MAP charts, with a bound past the song end, consistent with the byte-identity promise for other charts? [Consistency, Spec §FR-012, FR-008]
- [x] CHK011 Do the bar-count rule (FR-011) and the user-story 4 numbers agree? [Consistency, Spec §US4]
- [x] CHK012 Is the self-check unchanged and consistent with markers and names being outside it? [Consistency, Spec §FR-013]

## Acceptance Criteria Quality

- [x] CHK013 Does each ledger item AC-1..AC-4 map to a measurable criterion? [Measurability, Spec §SC-001..SC-004]
- [x] CHK014 Are research's planted items (10 markers, no-marker diagnostic, no-title diagnostic) covered? [Coverage, Spec §US1, US2]

## Edge Cases, Non-Functional, Assumptions

- [ ] CHK015 Are duplicate markers on one bar line (merge) and markers at or after the last note's bar (bars extended) addressed? [Edge Case, Spec §Edge Cases, FR-002, FR-003]
- [x] CHK016 Are byte-identical reruns required? [Non-Functional, Spec §FR-014]
- [x] CHK017 Is it stated that real-song checks and the fidelity re-run reporting are outside this feature? [Assumption, Spec §Assumptions]
- [x] CHK018 Is the MCP tool's behaviour stated? [Dependency, Clarifications]

## Session 2026-12-19 (b): marker-exact sections

- [ ] CHK019 Is it stated that a marker on a bar line starts its section at exactly that bar with exactly its name, and that no crossing note moves it? [Completeness, Spec §FR-002, FR-003]
- [ ] CHK020 Is the counting of crossing notes defined (code, per note, diagnostic not loss)? [Clarity, Spec §FR-003, FR-014]
- [ ] CHK021 Is merging limited to markers on the same bar line, with which marker keeps the bar and name and how the others are reported? [Clarity, Spec §FR-003, Edge Cases]
- [ ] CHK022 Is "no marker is dropped" consistent with the bar-layout rule (bars cover every marker) and the no-trailing-bar rule? [Consistency, Spec §FR-002, FR-011]
- [ ] CHK023 Is the off-grid snapping rule defined for ties and for a later line that would be the song end, and reported per marker? [Clarity, Spec §FR-002]
- [ ] CHK024 Is the MAP-chart TAKE overhang bounded in ticks (4 x PPQ past the song end) and kept apart from charts without MAP lines? [Measurability, Spec §FR-012]
- [ ] CHK025 Do the splits of over-long segments keep the MG-3714 free-line rule without contradicting marker-exact starts? [Consistency, Spec §FR-003, FR-004]
- [ ] CHK026 Is SC-006 measurable with planted inputs only (anticipations at all 10 starts, off-grid marker, two markers on one bar, note-exact)? [Measurability, Spec §SC-006, US1 scenarios 4-5]
- [ ] CHK027 Is the removed code markers_dropped absent from the spec, data model and contract, replaced by markers_merged? [Consistency, data-model.md, contracts/chart-lane-name.md]

## Notes

- `/speckit-implement` reads this checklist's state and never changes its markers.
