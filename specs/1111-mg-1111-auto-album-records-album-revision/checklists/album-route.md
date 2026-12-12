# Album Route Requirements Checklist: Auto album records an album revision

**Purpose**: Unit tests for the requirements of MG-1111 (album write, result contract, E32 step list, tests)
**Created**: 2026-12-12
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means the reviewer judged the requirement-quality item met; it does not mean the code is done.

## Requirement Completeness

- [x] CHK001 Is the album content stored by a run fully specified (which album, which tracks, which branch per track, base, author, reason)? [Completeness, Spec §FR-001]
- [x] CHK002 Is the moment of the album write relative to the decision-log stop record specified? [Completeness, Spec §FR-002]
- [x] CHK003 Are the result members added to mg.auto.album_run/1 named with their types? [Completeness, Spec §FR-002, data-model.md]
- [x] CHK004 Is the list of album commands that must read the stored album stated? [Completeness, Spec §US1, Assumptions]
- [x] CHK005 Is the exact E32 album step (command, unit, step name, position) specified? [Completeness, Spec §FR-006]
- [x] CHK006 Are the tests that prove each acceptance item named? [Completeness, Spec §SC-001..SC-004]

## Requirement Clarity

- [x] CHK007 Is "naming every track branch" made precise (branch ids vs names, order)? [Clarity, Spec §FR-001, Assumptions]
- [x] CHK008 Is "the real studio, not the simulated one" tied to a named binary and test? [Clarity, Spec §SC-001]
- [x] CHK009 Is the replay behaviour for step lists without the album step stated as byte-identical? [Clarity, Spec §FR-006, US2]

## Requirement Consistency

- [x] CHK010 Is the album write consistent with the earlier "never changes the stored album" rule, with the owner decision cited? [Consistency, plan Constitution Check]
- [x] CHK011 Do the clarifications (no new record kind) agree with FR-002 and the decision-log contract? [Consistency, Spec §Clarifications, contract]
- [x] CHK012 Is "MG-746 guard and exemption unchanged" consistent across spec, plan and contract? [Consistency, Spec §FR-004]

## Scenario and Edge Case Coverage

- [x] CHK013 Are an existing album head, no tracks, unproduced tracks, cancelled/budget stops and `--guard off` covered? [Coverage, Spec §Edge Cases]
- [x] CHK014 Is the failure of the album write specified (error code, state left behind, no rollback)? [Exception Flow, Spec §Edge Cases, contract]
- [x] CHK015 Is the repaired-track case (album names the accepted repair branch) specified? [Coverage, Spec §US1 scenario 3]
- [x] CHK016 Is the behaviour of a refused album step in the E32 replay specified? [Exception Flow, contract]

## Non-Functional, Privacy, Determinism

- [x] CHK017 Are offline/no-provider and no-promotion rules stated? [Non-Functional, Spec §FR-004, FR-007]
- [x] CHK018 Is determinism of results stated, including what may differ between reruns (branch ids)? [Non-Functional, Spec §Clarifications, research R5]
- [x] CHK019 Is the writing actor and its permission (person, not assistant) stated? [Security, Spec §Clarifications]

## Dependencies and Assumptions

- [x] CHK020 Are the dependencies on MG-746 (guard), MG-768 (album loop) and the album store named? [Dependency, Spec §Input, plan]
- [x] CHK021 Is the assumption that no `album show` command exists recorded with the chosen alternative? [Assumption, Spec §Assumptions]
