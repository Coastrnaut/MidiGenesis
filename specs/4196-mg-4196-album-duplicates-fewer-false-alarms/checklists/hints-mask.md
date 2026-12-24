# Hints and Mask Checklist: MG-4196

**Purpose**: Requirements quality for the verdict rule, the bent-use rule, the readers and recorded results, and the planted faults
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means a reviewer judged the requirement written well enough; it does not mean the code is done. Boxes are
left open for the reader.

## Verdict rule

- [x] CHK001 Is each representation and flag kind assigned to exactly one of flagged and worth a look? [Clarity, Spec §FR-001] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK002 Is the album verdict's order (flagged, worth a look, clear, too few songs) stated? [Completeness, Spec §FR-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK003 Is it stated that the reference screen still never votes, also for worth-a-look pairs? [Consistency, Spec Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK004 Is "copies in another mode are still shown" defined so it can be measured (which verdicts count as shown)? [Measurability, Spec US2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK005 Is the rejected alternative (contour plus rhythm counts as flagged) recorded with its reason? [Assumption, Research R-1] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Bent-use rule

- [x] CHK006 Are the rhythm, the share of exact notes and the semitone limit of a bent use all given as numbers? [Clarity, Spec §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK007 Is the 2-semitone limit backed by a stated property of FOLLOW HARMONY? [Assumption, Spec Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK008 Are the near misses (a missing note, a note moved by 3) specified as not masked? [Edge Case, Spec US3] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK009 Is it stated which forms (prime, inverted, retrograde) can be bent? [Coverage, Spec Clarifications] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK010 Is the span that a bent use masks defined? [Completeness, Data Model] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Readers and recorded results

- [x] CHK011 Is every reader of the verdict or the output listed with what it does after the change? [Completeness, Spec §FR-008] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK012 Is it stated which recorded files change on purpose (the recorded guard report and its checksum) and which stay (e32 evidence)? [Traceability, Plan] -> wrong at cf0460ec29 (C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md): plan.md Testing said guard tests re-recorded; now the recorded guard report and its checksum stay; repaired in the reader's words, open for a second look -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): plan.md:19-20 and 26 (the recorded guard report, its checksum and all recorded results keep their bytes), spec.md:96-100 and research.md R-4 say the same: no recorded file changes.
- [x] CHK013 Is "the scores do not change" bounded to albums without a bent use, with the values listed? [Clarity, Spec §FR-006] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK014 Is the new schema and guard version named, and the change of every word in the output listed? [Completeness, Spec §FR-007] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK015 Is the effect on the guard controls and their baseline stated? [Coverage, Spec Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Planted faults and tests

- [x] CHK016 Is one planted fault given for AC-1 and one for AC-3, each the present behaviour? [Completeness, Spec §FR-009] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK017 Is at least one test on the user's way (the studio command)? [Coverage, Spec §FR-010] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK018 Is research's measurement on its 276 pairs kept apart from the branch's tests? [Scope, Spec §SC-006] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK019 Are the song kinds the change covers named? [Scope, Spec Assumptions] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)
- [x] CHK020 Is each AC (1-4) mapped to at least one FR? [Traceability, Spec §FR] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at cf0460ec29)

## Notes

- `/speckit-implement` reads these boxes and never changes them.
