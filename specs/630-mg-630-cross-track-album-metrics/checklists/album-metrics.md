# Album Metrics Requirements Checklist: Cross-track album metrics

**Purpose**: Unit tests for the requirements of MG-630 (motif recurrence, album curves, CLI, invariants)
**Created**: 2026-12-03
**Feature**: [spec.md](../spec.md)

**Ownership**: reviewer-owned. `[x]` means the reviewer judged the requirements-quality criterion satisfied; it does
not mean implementation is complete. Generated unchecked for the lead.

## Requirement Completeness

- [x] CHK001 - Are all four searched motif forms (prime, inversion, retrograde, retrograde inversion) named and defined in terms of intervals? [Completeness, Spec §FR-001]
- [x] CHK002 - Is the set of searched lines (which tracks, how polyphony is reduced, drum exclusion) fully specified? [Completeness, Spec §FR-003]
- [x] CHK003 - Are all fields recorded per hit listed, including how transposition is measured for inverted and retrograde forms? [Completeness, Spec §FR-004]
- [x] CHK004 - Are all four curves and every derived descriptor (differences, directions, peak, trough, range, direction changes) defined? [Completeness, Spec §FR-006]
- [x] CHK005 - Are the album summary values enumerated with ids, kinds and definitions? [Completeness, Spec §FR-007, contracts/album-metrics.md]
- [x] CHK006 - Is the CLI output defined for both text and JSON forms? [Completeness, Spec §FR-010]

## Requirement Clarity

- [x] CHK007 - Is "exact" pitch matching unambiguous (chromatic semitone intervals, any transposition)? [Clarity, Spec §FR-002]
- [x] CHK008 - Is the tolerated rhythm variation stated explicitly (rhythm never decides a hit; exact/scaled/free labels defined)? [Clarity, Spec §FR-002]
- [x] CHK009 - Is "recurring" quantified (at least 2 tracks with a hit)? [Clarity, Spec §FR-005]
- [x] CHK010 - Is the flat-step threshold for the direction string quantified? [Clarity, Spec §FR-007b]
- [x] CHK011 - Are peak and trough tie rules (first position) stated? [Clarity, Spec §US2]
- [x] CHK012 - Is the minimum searchable motif length quantified with its rationale? [Clarity, Spec Edge Cases]

## Requirement Consistency

- [x] CHK013 - Is the energy definition used by the curves the same as the MG-629 combined energy and plan energy? [Consistency, Spec §FR-006, §FR-011]
- [x] CHK014 - Is the treatment of tracks without a song version consistent between the curves and the motif table? [Consistency, Spec Clarifications]
- [x] CHK015 - Are the hit-counting rule (every start position) and the recurrence rule (tracks with a hit) consistent with the P0 prototype cited as evidence? [Consistency, Spec §FR-007a]

## Acceptance Criteria Quality

- [ ] CHK016 - Is the fixture-EP motif oracle stated per motif and per track, including expected forms and rhythm labels? [Measurability, Spec §SC-001]
- [ ] CHK017 - Are the hand-computed curve values and tolerances written down so a reviewer can recompute them? [Measurability, Spec §SC-002, research.md]
- [x] CHK018 - Is a negative oracle (a line without the motif yields zero hits) required? [Measurability, Spec §SC-003]
- [x] CHK019 - Is the performance expectation quantified? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [x] CHK020 - Are empty album, empty bible and no-song-version cases specified? [Coverage, Spec Edge Cases]
- [x] CHK021 - Is the behaviour for symmetric motifs that match in two forms at once specified? [Edge Case, Spec Edge Cases]
- [x] CHK022 - Is the behaviour for rests inside a motif specified for both pitch and rhythm? [Edge Case, Spec Edge Cases]
- [x] CHK023 - Is the refusal when no album exists specified for the CLI verb? [Exception Flow, Spec §US3]
- [x] CHK024 - Is the failure for an invalid bible motif body or mismatched input sizes specified? [Exception Flow, data-model.md]

## Non-Functional, Invariants and Evidence

- [x] CHK025 - Is the read-only nature (no revision, no lock change, nothing persisted) stated for both core and CLI? [Durability, Spec Clarifications, §FR-010]
- [x] CHK026 - Is the absence of network and provider contact required? [Security, Spec §FR-009, Assumptions]
- [x] CHK027 - Is it stated that no personal data or transcripts enter the output? [Privacy, Gap]
- [x] CHK028 - Is keyboard access addressed (CLI only; no new UI) or explicitly out of scope? [Accessibility, Gap]
- [x] CHK029 - Is the "guards/descriptors, not quality scores" labelling required for every value? [Honesty, Spec §FR-008]
- [x] CHK030 - Is regression protection of the MG-629 album behaviour required? [Regression, Spec §FR-011, §SC-005]
- [x] CHK031 - Are the limitations (chromatic only, no ornaments/fragments, one EP of evidence) documented? [Assumption, Spec Assumptions]
- [x] CHK032 - Is the decision to keep album values out of the per-song catalogue recorded with its rationale? [Traceability, Spec Clarifications]

## Notes

- `/speckit-implement` reads checklist state but does not modify markers.
