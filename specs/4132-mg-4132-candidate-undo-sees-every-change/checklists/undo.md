# Undo Checklist: Undo of a kept candidate never drops a later change without a word

**Purpose**: Requirement quality for the whole-song rule, the reasons, old records and the person's ways
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.
`/speckit-implement` reads these markers and never changes them.

## Requirement Completeness

- [x] CHK001 - Are all parts of the song that count as a change listed, with what is left out? [Completeness, Spec §FR-001, Clarifications] (met: FR-001 lists every part; clarification 1 leaves out the id counter, FR-001 the plan text "mgl.plan")
- [x] CHK002 - Is the fixed list of change words and their order given? [Completeness, Spec §FR-002] (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: FR-002 twelve words in order; candidate_record.cpp:89, candidate_flow.cpp:602)
- [x] CHK003 - Is the behaviour without a later change stated as "as today"? [Completeness, Spec §FR-003] (met: FR-003 and US1 scenario 3)
- [x] CHK004 - Is the check before Apply covered by the same rule, and its reason words given? [Completeness, Spec §FR-004] (met: FR-004; the contract gives "the song changed after this candidate was made (<kinds>)")
- [x] CHK005 - Are old records' ids and hashes required to stay unchanged, with what "unchanged" means? [Completeness, Spec §FR-005, §SC-004] (met: FR-005 and SC-004: byte for byte, not recomputed or rewritten)

## Requirement Clarity

- [x] CHK006 - Is it defined which locks count (track, note, section, chord, region)? [Clarity, Spec Edge Cases] (met: Edge Cases name region, track, note, section and chord locks)
- [x] CHK007 - Is the wording for several kinds at once given with an example? [Clarity, Clarifications] (met: clarification 2 with an example)
- [x] CHK008 - Is "nothing is lost" made concrete (the song stays at the version before Undo)? [Clarity, Spec US1] (met: US1 independent test: the current version is the one before Undo)

## Requirement Consistency

- [x] CHK009 - Is the change-kind list the same in the spec, the data model and MG-4133? [Consistency, Spec §FR-002] (met: spec FR-002, data-model and MG-4133 Assumptions use one list)
- [x] CHK010 - Do the spec's command-line words agree with the plan (no new command, the shared rule on `studio chart patch`)? [Consistency, Spec §FR-006, Clarifications] (met: FR-006 and clarification 3 match plan research R4)

## Acceptance Criteria Quality

- [x] CHK011 - Does each ledger AC (AC-1..5) map to a story, FR or SC that can be measured? [Traceability, Spec US1-US3, §FR-006] (met: AC-1 US1; AC-2 FR-003; AC-3 US2/FR-004; AC-4 US3/FR-005; AC-5 FR-006)
- [x] CHK012 - Is the planted fault for AC-1 named? [Measurability, Spec §SC-003] (met: SC-003 names today's note-only comparison)
- [x] CHK013 - Is "one test each" for the five kinds expressed as a count? [Measurability, Spec §SC-001] (met: SC-001: 5 of 5)

## Scenario and Edge Case Coverage

- [x] CHK014 - Is a later note change covered? [Coverage, Spec Edge Cases] (met: Edge Cases: later note change refused, reason "notes")
- [x] CHK015 - Is the case of a change made and then reverted before Undo covered? [Edge Case, Spec Edge Cases] (met: Edge Cases: back at the result, Undo works)
- [x] CHK016 - Is the case of a candidate that was never applied covered? [Exception Flow, Gap] (met: was a gap; Edge Cases line added 12-22 (refused as today))

## Dependencies and Assumptions

- [x] CHK017 - Is the boundary with the Apply step owned by MG-4146 stated? [Dependency, Spec Assumptions] (met: Assumptions: Apply is MG-4146's; only the check it calls changes)
- [x] CHK018 - Is the assumption that full base and result songs are already kept stated? [Assumption, Spec Assumptions] (met: Assumptions: full base and result already kept)

## Public pages

- [x] CHK019 - Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-007] (right, reader HH at 0be85dc972, C:/GIT/MidiGenesis-tmp/rechecks/read-hh-lost-work.md: docs/guides/professional.md "Versions and branches" :160-177, changed, true of the code)

## Notes

- Reviewer: the lead's rule is that each item is judged against spec, plan and contracts before analyze.
