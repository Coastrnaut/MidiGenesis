# Engine Swaps Checklist: Every reply names the engine that played (MG-4274)

**Purpose**: Judge the wording of the requirements: honest answers, unchanged bytes, clear scope
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Ownership**: `[x]` means an independent reader found the requirement well written. It says nothing about the code.

## Requirement Completeness

- [x] CHK001 Is it said which facts each entry must hold, also for a silent section? [Completeness, Spec §FR-002] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK002 Are all places that must give the list named one by one? [Completeness, Spec §FR-003, FR-005 to FR-009] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK003 Is it said what happens to a swap when a later step writes the section again? [Completeness, Spec §FR-007, Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Clarity

- [x] CHK004 Are "asked", "played" and "swap" defined before they are used? [Clarity, Spec §Input] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK005 Is it clear which swaps an answer to an edit lists and which it leaves out? [Clarity, Spec §FR-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK006 Is it clear why the asked engine stays in a search entry beside the one that played? [Clarity, Spec §FR-006] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Requirement Consistency

- [x] CHK007 Do the rule "no byte changes without a swap" and the new field in the tool descriptions agree? [Consistency, Spec §FR-010, SC-002] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK008 Do the rule about saved songs and the rule about the generator's report agree? [Consistency, Spec §FR-009, FR-012] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Acceptance Criteria Quality

- [x] CHK009 Can each success criterion be judged by a test without knowing the code? [Measurability, Spec §SC-001 to SC-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK010 Does each user story have a Given/When/Then for the case without a swap? [Acceptance Criteria, Spec §User Stories 1 to 3] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Scenario and Edge Case Coverage

- [x] CHK011 Are the refused edit, the silent section, equal section names and a partly written section covered? [Coverage, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK012 Is it said what a tool does with a very long list, so that nothing is cut without a word? [Edge Case, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Dependencies and Assumptions

- [x] CHK013 Is the border to MG-4278 and MG-4262 stated, and that they can use the same list? [Scope, Spec §FR-001, Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK014 Is the decision about the text in saved songs written down with its reason? [Assumption, Spec §Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK015 Is it said that the order of versions does not change because of a swap? [Clarity, Spec §FR-011] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## The Number of Swaps (ruling of 2026-12-23)

- [x] CHK016 Is it said when the number is given as 0 and when it is left out, so that "no swap" and "nobody looked" cannot be mixed up? [Clarity, Spec §FR-014, Edge Cases] -> wrong on reader NN (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md): the other arms of studio auto run give the list (studio_auto.cpp:476-481, :542); edge case, FR-015 and a contract row in NN's words; open for a second look -> right, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): FR-014, FR-015, the edge case "Nobody looked for swaps" and the contract row for the other arms say it for every place; docs/guides/engines.md:158-160 agrees
- [x] CHK017 Are the results that do not get the number named one by one, each with its reason? [Completeness, Spec §FR-015] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK018 Do "byte for byte the same" and the new number 0 agree everywhere in the spec? [Consistency, Spec §FR-010, SC-002, User Stories 1 and 2] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK019 Can "the same content on every route" be judged by comparing two answers? [Measurability, Spec §FR-016] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK020 Does an acceptance scenario ask for one song with a swap in one section only, one song without, and unchanged hashes of both? [Acceptance Criteria, Spec §User Story 1] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK021 Which public page names this behaviour, and does it change with this feature? [Completeness, Spec §FR-017, docs/guides/engines.md "Engine limits"] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## The Whole-Song Draft (found by the independent reader, 2026-12-23)

- [x] CHK022 Is it said which version the list of a whole-song draft describes when review rounds changed it? [Clarity, Spec §FR-004] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK023 Are parts that no engine wrote (not written, or written by a language model) covered? [Edge Case, Spec §Edge Cases] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)
- [x] CHK024 Is it said which route to the same draft is left to another feature? [Scope, Spec §Assumptions] -> right on reader NN at 28d6e2f7de (C:/GIT/MidiGenesis-tmp/rechecks/read-nn-gate1.md)

## Notes

- The boxes stay open for the independent reader.
- CHK014 was written while the question about the text in saved songs was open. It has been decided since; the item now asks for the decision.
