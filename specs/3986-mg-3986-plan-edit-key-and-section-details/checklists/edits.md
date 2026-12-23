# Edits Checklist: A plan edit of the key or a section name is used in full, or refused with a reason

**Purpose**: are the requirements for key and section edits complete, clear and testable?
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reader found the requirement well written. The author leaves every box open. `/speckit-implement` reads the boxes
and doesn't change them.

## Requirement Completeness

- [ ] CHK001 Is the result given for every combination of rename, move, add and remove? [Completeness, Spec FR-008]
- [ ] CHK002 Is it stated which key texts must be read, with examples for each way of writing? [Completeness, Spec FR-001, Contract]
- [ ] CHK003 Is it stated what happens with tracks that name a renamed or a removed section? [Completeness, Spec FR-006, FR-008]
- [ ] CHK004 Are the content of each refusal message and the time of the refusal given? [Completeness, Spec FR-003, FR-005, FR-008]

## Requirement Clarity

- [ ] CHK005 Is "read in full" clear for a text that holds more than a key? [Clarity, Spec FR-003, Edge Cases]
- [ ] CHK006 Is the meaning of a tonic without a mode given, also for a small letter? [Clarity, Spec FR-002, Edge Cases]
- [ ] CHK007 Is it clear when two names count as the same? [Clarity, Spec FR-008]
- [ ] CHK008 Is it clear which names a plan can have? [Clarity, Contract] -> wrong on reader MM at records/gate-1, C:/GIT/MidiGenesis-tmp/rechecks/read-mm-gate1.md: a name has at most 64 characters (ast.h:54, notation.cpp:111); edge case and contract row now say so; text in MM's words, open for a second look

## Requirement Consistency

- [ ] CHK009 Do the window and the brief file follow the same rules for a key? [Consistency, Spec FR-005] -> wrong on reader MM at records/gate-1, C:/GIT/MidiGenesis-tmp/rechecks/read-mm-gate1.md: a brief file with an empty key.value is refused (studio_song.cpp:124-127), the window keeps the plan's key; FR-005 now says so; no test has it yet; text in MM's words, open for a second look
- [ ] CHK010 Do the table, the scenarios and the clarifications agree about exchanged names and about a removed name that is used again? [Consistency, Spec US3, FR-008]
- [ ] CHK011 Do "same bytes" and the changed reading of `E` agree, that is, is it clear which texts were used correctly before? [Consistency, Spec FR-010]

## Acceptance Criteria Quality

- [ ] CHK012 Can each success criterion be decided from the generated text and the stored records alone? [Measurability, Spec SC-001 to SC-004]
- [ ] CHK013 Does every ledger row have a scenario and a planted fault? [Traceability, Spec Acceptance]

## Scenario and Edge Case Coverage

- [ ] CHK014 Are saving, closing and opening again covered for a renamed section? [Coverage, Spec US2, FR-007]
- [ ] CHK015 Are plans stored before this change covered, with and without a key that was ignored then? [Coverage, Edge Cases]
- [ ] CHK016 Is it stated what an older version of the program does with a renamed section? [Coverage, Edge Cases]
- [ ] CHK017 Is a failure when the approved plan is shown again covered? [Coverage, Spec FR-012]

## Dependencies & Assumptions

- [ ] CHK018 Are the readers that must not change named (prompt, measurement)? [Assumption]
- [ ] CHK019 Is it stated that no AI is contacted and nothing is sent again? [Assumption, Spec SC-004]
- [ ] CHK020 Is the border to the neighbour features stated? [Dependency, Assumptions]
