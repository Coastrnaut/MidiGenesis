# Album Truth Checklist: The automatic album names only songs that exist (MG-4262)

**Purpose**: Tests the requirements about what the replies say when a song is missing or a part is silent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: A ticked box means that an independent reader judged the requirement to be well written. It does not say that anything is built.

## Requirement Completeness

- [ ] CHK001 Is it stated which commands and which way of the app must refuse a text with a mistake? [Completeness, Spec §FR-001, §FR-004]
- [ ] CHK002 Is everything named that a refused run must not write or contact? [Completeness, Spec §FR-003]
- [ ] CHK003 Is it stated where a missing song must not appear, and what stands in its place? [Completeness, Spec §FR-005]
- [ ] CHK004 Are all four commands named that pass on the warnings? [Completeness, Spec §FR-008]
- [ ] CHK005 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK006 Are "compiles", "made" and "compiler warning" defined? [Clarity, Spec §Input]
- [ ] CHK007 Is it clear which outcome a run with a missing song has, for each reason of stopping? [Clarity, Spec §FR-006]
- [ ] CHK008 Is it clear which parts the error message must have? [Clarity, Spec §FR-002]
- [ ] CHK009 Is it clear whether the command itself succeeds or fails in both cases? [Clarity, Spec §FR-002, §FR-006]

## Requirement Consistency

- [ ] CHK010 Do the clarifications, the scenarios and the requirements name the same outcome and the same empty place? [Consistency, Spec §FR-005, §FR-006]
- [ ] CHK011 Is the border to MG-4274, MG-4278 and MG-4264 free of overlap? [Consistency, Spec §FR-009, §Assumptions]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be measured without knowing the code? [Measurability, Spec §SC-001 to §SC-004]
- [ ] CHK013 Is it stated what may differ when two replies are compared? [Measurability, Spec §SC-004]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are several mistakes, mistakes in every text, and an empty text covered? [Coverage, Spec §Edge Cases]
- [ ] CHK015 Is the case covered where the brief named an older song for a track that then failed? [Edge Case, Spec §Edge Cases]
- [ ] CHK016 Is it stated what happens to a warning when a repair removes its cause? [Edge Case, Spec §FR-008, §Edge Cases]
- [ ] CHK017 Is the good case, without any of this, protected by a requirement? [Coverage, Spec §FR-010]

## Dependencies & Assumptions

- [ ] CHK018 Is the dependence on the shared list of MG-4274 stated? [Dependency, Spec §FR-009]
- [ ] CHK019 Are privacy, no provider contact and no silent resend covered for a refused run? [Coverage, Spec §FR-003]

## Notes

- `/speckit-implement` reads these boxes and does not change them.
