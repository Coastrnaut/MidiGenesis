# Import Correctness Checklist: ABC octave clefs, header places and large files

**Purpose**: Review the quality of the MG-4064 requirements before implementation
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means the reviewer judged the requirement quality item met; it does not mean the work is done.

## Requirement Completeness

- [x] CHK001 Is the octave rule stated for both spellings, with and without `clef=`? [Completeness, Spec §FR-001] Note: FR-001 "with or without `clef=`"; US1/1-2.
- [x] CHK002 Are the plain clef and layout words that still import listed by name? [Completeness, Spec §FR-002] Note: FR-002 lists treble, bass, alto, tenor, perc, none, middle=, stafflines=, stem=.
- [x] CHK003 Are header places required for every header field the plan checks (metre, tempo, key, unit length)? [Completeness, Spec §FR-003] Note: fixed in this review: FR-003 names M:, Q:, K: and says why L: needs no new place. -> right on second look, reader GG A13 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands
- [x] CHK004 Is the note-list place of each header value named (`/meter`, `/tempo`, `/key`, `/ppq`)? [Completeness, Spec §FR-003] Note: fixed in this review: FR-003, data model and contract now name /meter, /tempo, /key, /ppq alike. -> right on second look, reader GG A13 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands
- [x] CHK005 Is the size limit given as an exact byte count, and is "before its text is read" stated? [Completeness, Spec §FR-004] Note: FR-004 gives 1048576 bytes and "before its text is read".

## Requirement Clarity

- [x] CHK006 Is the octave refusal message given word for word? [Clarity, Spec §FR-001] Note: FR-001 and the contract give the text.
- [x] CHK007 Is the size refusal message, code and exit code given exactly? [Clarity, Spec §FR-004, Clarifications] Note: FR-004 and Clarifications Q3: message, mgl.schema.too_large, exit 4.
- [x] CHK008 Is the planted fault `bare-octave-ignored` described precisely enough to know what the check must refuse? [Clarity, Spec §FR-007] Note: fixed in this review: FR-007 says the check is given exit 0 and a written plan and must fail.

## Requirement Consistency

- [x] CHK009 Do the spec, the contract and the quickstart use the same octave message and the same place format? [Consistency] Note: spec FR-001, contract item 1 and quickstart step 1 share the message; place format "line <L>, column <C>".
- [x] CHK010 Does the octave rule agree with the MG-1600 rule that octave and transpose settings are refused? [Consistency, Spec §Assumptions] Note: Assumptions item 1 and research R1.
- [x] CHK011 Does FR-003's list of header fields match the data model's place fields? [Consistency, Spec §FR-003, data-model] Note: after the CHK004 fix, FR-003 and data-model list the same four places. -> right on second look, reader GG A13 at 63b4f22ff5, C:/GIT/MidiGenesis-tmp/rechecks/read-gg-repairs.md: stands

## Acceptance Criteria Quality

- [x] CHK012 Are SC-001..SC-005 counted outcomes that a test can check without judgement? [Measurability] Note: SC-001..SC-005 are counts or exact codes.
- [x] CHK013 Is "the same plan text as today" tied to named existing inputs? [Measurability, Spec §FR-005, Plan §Goldens] Note: FR-005 with Plan §Goldens (cli.mgl_import and the core case).

## Scenario and Edge Case Coverage

- [x] CHK014 Are `+8` and `-8` octave words on bass and treble both covered by scenarios? [Coverage, Spec §US1] Note: US1/1-3 cover treble-8, bass+8, treble+8, bass-8.
- [x] CHK015 Is the case of the clef name (`Treble-8`) settled? [Edge Case, Spec §Edge Cases, Clarifications] Note: Clarifications Q2 and Edge Cases item 1.
- [x] CHK016 Is a missing or unreadable file kept apart from the size refusal? [Edge Case, Spec §Edge Cases] Note: Edge Cases last item.
- [x] CHK017 Is the boundary (exactly 1 MiB) stated? [Edge Case, Spec §US3/2] Note: US3/2 "exactly 1 MiB or less".

## Non-Functional and Dependencies

- [x] CHK018 Is one test through the real `midigenesis mgl import` command required? [Coverage, Spec §FR-007] Note: FR-007 and Assumptions last item.
- [x] CHK019 Are offline running and no spend stated? [Spec §FR-007] Note: FR-007 first clause.
- [x] CHK020 Is it stated that MG-1600's gated spec folder is not edited? [Dependency, Spec §Assumptions] Note: Assumptions item 3; contract header.

## Notes

- Reviewed one by one on 2026-12-22: 17 met as written, 3 (CHK003, CHK004, CHK008) met after spec, plan, data-model and contract fixes in the same commit.
