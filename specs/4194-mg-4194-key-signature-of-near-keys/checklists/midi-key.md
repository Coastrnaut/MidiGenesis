# MIDI key signature checklist: MG-4194

**Purpose**: review the quality of the requirements for the version 3 key signature of keys without an exact signature
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement met as written; it does not mean the code is done. Boxes are left
open for the reviewer.

## Requirement Completeness

- [x] CHK001 Is the rule stated for every one of the 23 scales the song language accepts, with the written signature named for each group? [Completeness, Spec §FR-001, §FR-002, contracts/key-signature.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK002 Are scales with neither third or with both thirds given an explicit signature? [Completeness, Spec §FR-002, Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK003 Is reading a file written before the change covered, including which key comes back? [Completeness, Spec §FR-006, §SC-004] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK004 Are key changes inside a song and the declared key of an MG Chart covered by the same rule? [Coverage, Spec Clarifications, Edge Cases] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Clarity

- [x] CHK005 Are "minor third" and "major third" defined as 3 and 4 semitones above the root, so the rule can be applied without musical judgement? [Clarity, Spec §FR-001] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK006 Is the remark's exact wording given for at least one changed key, including the written key and its sharps or flats? [Clarity, Spec §US1, §FR-004] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK007 Is "no note changes" bounded to a stated set of events (notes, controllers, tempo, other events)? [Clarity, Spec §FR-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Requirement Consistency

- [x] CHK008 Is the church-mode exception consistent with AC-1's "each scale the grammar allows", and is the reason recorded where the reader of AC-1 will see it? [Consistency, Spec §FR-003, Clarifications, Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK009 Do the spec, research and contract name the same five changed scales? [Consistency, Spec §US2, research.md R1, contracts/key-signature.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK010 Is the statement that versions 1 and 2 keep their bytes consistent across spec, plan and contract? [Consistency, Spec §FR-007] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)

## Acceptance Criteria Quality

- [x] CHK011 Can SC-002 (276 keys) be checked against a rule taken from the scale's notes rather than a copied table? [Measurability, Spec §SC-002, quickstart.md] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK012 Is "the present choice" planted fault described so that it must fail on exactly the changed scales? [Acceptance Criteria, Spec §US2 scenario 2, quickstart.md PF-1] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK013 Does each acceptance criterion (AC-1, AC-2, AC-3) have a test on the user's way, through a command a person runs, or is it said why it can't have one? [Coverage, quickstart.md] -> right, reader QQ at 0d91772b89 (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): quickstart.md:7-12, AC-1 and AC-2 through `midigenesis midi-export`, why AC-3 has no command; tests/cmake/mg4194_key_signature_cli.cmake does both, each with a planted fault

## Dependencies & Assumptions

- [x] CHK014 Is the list of files that change (AC-3) based on a recorded search, with the searched places and revision named? [Assumption, research.md R3, Spec §FR-008] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK015 Is the assumption that recorded runs reproduce with their own binaries stated, so that golden files of recorded runs stay untouched? [Assumption, Spec Assumptions, §SC-005] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK016 Is it stated that MGL, its grammar and its schema do not change? [Dependency, Spec Assumptions] (reader II at 90b2e863e0, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right)
- [x] CHK017 Which public page names this behaviour, and does it change with this feature? [Completeness, docs/guides/professional.md, SMF export version 3] -> right, reader QQ (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-qq-verdicts.md): docs/guides/professional.md:349-353 ("SMF export version 3"), changed by T008/T015; README:2643-2646 stays true
