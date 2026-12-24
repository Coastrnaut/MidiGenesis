# Album Truth Checklist: The automatic album names only songs that exist (MG-4262)

**Purpose**: Tests the requirements about what the replies say when a song is missing or a part is silent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: A ticked box means that an independent reader judged the requirement to be well written. It does not say that anything is built.

## Requirement Completeness

- [x] CHK001 Is it stated which commands and which way of the app must refuse a text with a mistake? [Completeness, Spec §FR-001, §FR-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK002 Is everything named that a refused run must not write or contact? [Completeness, Spec §FR-003] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK003 Is it stated where a missing song must not appear, and what stands in its place? [Completeness, Spec §FR-005] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK004 Are all four commands named that pass on the warnings? [Completeness, Spec §FR-008] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Clarity

- [x] CHK006 Are "compiles", "made" and "compiler warning" defined? [Clarity, Spec §Input] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK007 Is it clear which outcome a run with a missing song has, for each reason of stopping? [Clarity, Spec §FR-006] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK008 Is it clear which parts the error message must have? [Clarity, Spec §FR-002] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK009 Is it clear whether the command itself succeeds or fails in both cases? [Clarity, Spec §FR-002, §FR-006] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Consistency

- [x] CHK010 Do the clarifications, the scenarios and the requirements name the same outcome and the same empty place? [Consistency, Spec §FR-005, §FR-006] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK011 Is the border to MG-4274, MG-4278 and MG-4264 free of overlap? [Consistency, Spec §FR-009, §Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Acceptance Criteria Quality

- [x] CHK012 Can each success criterion be measured without knowing the code? [Measurability, Spec §SC-001 to §SC-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK013 Is it stated what may differ when two replies are compared? [Measurability, Spec §SC-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK014 Are several mistakes, mistakes in every text, and an empty text covered? [Coverage, Spec §Edge Cases] -> wrong on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md): an empty text is refused by the brief reader first (autonomous_album.cpp:257, studio_auto.cpp:892, exit 4); first edge case in NN's words; open for a second look -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): US1 sc. 3, the edge case "Every text has a mistake", the empty text refused with exit 4 (`studio.parse.album_brief`); autonomous_album.cpp:257 and studio_auto.cpp:936 do it
- [x] CHK015 Is the case covered where the brief named an older song for a track that then failed? [Edge Case, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK016 Is it stated what happens to a warning when a repair removes its cause? [Edge Case, Spec §FR-008, §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK017 Is the good case, without any of this, protected by a requirement? [Coverage, Spec §FR-010] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Dependencies & Assumptions

- [x] CHK018 Is the dependence on the shared list of MG-4274 stated? [Dependency, Spec §FR-009] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK019 Are privacy, no provider contact and no silent resend covered for a refused run? [Coverage, Spec §FR-003] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Notes

- `/speckit-implement` reads these boxes and does not change them.
