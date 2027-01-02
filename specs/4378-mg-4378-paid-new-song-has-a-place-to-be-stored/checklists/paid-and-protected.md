# Paid Answers and Protected Notes Checklist: A paid AI answer has a place in a song that already holds AI notes

**Purpose**: Check whether the requirements say completely, clearly and without contradiction where a paid answer goes in a song that holds AI notes, and that the protection of these notes stays
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that an independent reader found the requirement well written. It does not mean that the work is done. The builder ticks nothing here; `/speckit-implement` reads the boxes and
doesn't change them.

## Requirement Completeness

- [ ] CHK001 Is every place named where a paid answer meets the refusal today, each with what happens there? [Completeness, Spec §Background]
- [ ] CHK002 Is it said for every other writer of proposals that it stays as today, and why? [Completeness, Spec §Assumptions]
- [ ] CHK003 Is it specified what happens to an answer that the song refuses for another reason? [Completeness, Spec §FR-006]
- [ ] CHK004 Are all ways on named that the refusal of song create has to tell? [Completeness, Spec §FR-008]
- [ ] CHK005 Is it specified how a plan that was paid for before this feature can still be used? [Completeness, Spec §FR-009]
- [ ] CHK006 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-011]

## Requirement Clarity

- [ ] CHK007 Is "AI step" defined so that a reader can tell a step in the studio from a command or an outside agent? [Clarity, Spec §Words]
- [ ] CHK008 Is the exception stated so narrowly that it covers one version of one line and no more? [Clarity, Spec §FR-002]
- [ ] CHK009 Is it clear which calls of song create are refused and which are not? [Clarity, Spec §FR-007]
- [ ] CHK010 Is "nothing was sent or booked" countable (requests, budget attempts, lines)? [Clarity, Spec §FR-007]

## Requirement Consistency

- [ ] CHK011 Do FR-001 to FR-003 agree with the owner's rule in MG-3573 FR-009, word for word where it lists what is refused? [Consistency, Spec §FR-003]
- [ ] CHK012 Do the requirements agree with MG-4447 on who may give a line its mark, and is only one exception described? [Consistency, Spec §FR-002]
- [ ] CHK013 Do FR-006 and MG-4131, MG-4400 say the same about answers that can't be stored? [Consistency, Spec §FR-006]
- [ ] CHK014 Is a dry run treated alike in the clarifications, the edge cases and FR-007? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [ ] CHK015 Can each success criterion be counted at the window or the command without looking into the program? [Measurability, Spec §SC-001 to §SC-005]
- [ ] CHK016 Does every requirement have a check and a planted fault that turns exactly that check red? [Traceability, Spec §Which test shows each requirement as broken]

## Scenario and Edge Case Coverage

- [ ] CHK017 Is it specified what the person sees after closing and opening the song between answer and approval? [Coverage, Spec §US1 scenario 4]
- [ ] CHK018 Is it specified what happens when the song changed while the AI worked? [Edge Case, Spec §Edge Cases]
- [ ] CHK019 Are lines that an older program left behind covered? [Edge Case, Spec §Edge Cases]
- [ ] CHK020 Is an alternative that was left interrupted before the repair covered, without a new send by itself? [Edge Case, Spec §Clarifications]

## Safety of Sends and Private Data

- [ ] CHK021 Is it stated that nothing is sent twice, that no provider is switched silently, and that sent texts stay the same? [Completeness, Spec §FR-010]
- [ ] CHK022 Is it stated what the mark and the kept refusal may hold, and that the words of the answer are not among it? [Privacy, Spec §Key Entities]

## Dependencies & Assumptions

- [ ] CHK023 Is the order after MG-4447 and MG-4443 stated, and what to do when MG-4447 changes? [Dependency, Spec §Assumptions]
- [ ] CHK024 Are the questions that only the lead or the owner can decide named as such? [Assumption, Spec §Clarifications, §Assumptions]
- [ ] CHK025 Is it clear which Apply counts as the person's acceptance, and what the kept mark says and protects? [Clarity, Spec §FR-012]
