# Messages Checklist: Small messages that report less than happened (MG-4264)

**Purpose**: Tests the requirements about what five replies say when something is missing
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: A ticked box means that an independent reader judged the requirement to be well written. It does not say that anything is built.

## Requirement Completeness

- [x] CHK001 Does each of the five cases have its own requirement that names what the reply must say? [Completeness, Spec §FR-001 to §FR-006] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK002 Is it stated which commands name a left-out track? [Completeness, Spec §FR-001, §FR-002] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK003 Is it stated that the help of the fill says the same as its reply? [Completeness, Spec §FR-005] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK004 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-009] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Clarity

- [x] CHK005 Is it clear how a track without a name, and a score part without a name, are named? [Clarity, Spec §FR-001, §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK006 Is it clear when a listed part counts as sounding? [Clarity, Spec §FR-003, §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK007 Is it clear which words of a request count as without effect, and which are knowingly not listed? [Clarity, Spec §FR-004, §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK008 Is "a part without music" told apart from a part that rests? [Clarity, Spec §FR-006, §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Requirement Consistency

- [x] CHK009 Is it stated the same way everywhere that success and exit codes stay? [Consistency, Spec §FR-008, §Assumptions] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK010 Is the border to MG-3857 and MG-4262 free of overlap? [Consistency, Spec §Assumptions] -> wrong on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md); the text is repaired by its builder (a7d59 on fix/small-waiting or a612), then a second look -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): the Assumptions name both borders (MG-3857 read-back, MG-4262 compiled warnings); MG-4262 spec.md:169 says the same

## Acceptance Criteria Quality

- [x] CHK011 Can each success criterion be measured without knowing the code? [Measurability, Spec §SC-001 to §SC-003] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK012 Does each story have a scenario for the good case, whose reply must not change? [Measurability, Spec §FR-007] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK013 Are damaged, unreadable and very many left-out tracks covered? [Edge Case, Spec §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK014 Is it stated what happens when a model, and not the built-in planner, made the plan? [Coverage, Spec §FR-004] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)
- [x] CHK015 Are a dry run and a fill that changes nothing covered? [Coverage, Spec §User Story 4, §Edge Cases] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Dependencies & Assumptions

- [x] CHK016 Is it stated that no message holds anything but names and words from the person's own file or request? [Privacy, Spec §FR-010] -> right on reader OO at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-oo-gate1.md)

## Notes

- `/speckit-implement` reads these boxes and does not change them.
