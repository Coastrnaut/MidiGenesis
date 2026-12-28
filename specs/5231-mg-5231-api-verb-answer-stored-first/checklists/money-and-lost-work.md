# Money and Lost Work Checklist: The answer of a Claude API request of the AI verbs is stored before it is used

**Purpose**: Unit tests for the requirements of MG-5231 (storing order, failure path, bringing back, used mark, privacy, neighbours)
**Created**: 2026-12-27
**Feature**: [spec.md](../spec.md)

Ownership: `[x]` means an independent reader judged the requirement well written; it says nothing about the code. The builder
ticks nothing (tick rule, owner 12-26). Defaults: depth standard, audience the outside reader before implement.

## Requirement Completeness

- [x] CHK001 Is the moment of storing fixed relative to the closing line and to showing the answer? [Completeness, Spec §FR-001, Clarifications]
- [x] CHK002 Is every kind of text that comes back listed as stored (whole, cut off, refused, with a failure, before a cancel), and is "a request that never left stores nothing" stated? [Completeness, Spec §FR-001, US1 AS4]
- [x] CHK003 Is the file name rule, including the next free name, defined so that two calls never share a file? [Completeness, Spec §FR-002, Key Entities]
- [x] CHK004 Are the states of a stored answer (unused, used, gone) and what moves it between them defined? [Completeness, data-model.md, Spec §FR-006, §FR-009]
- [x] CHK005 Is the `answer` line defined (call id, state, stored, fingerprint; no text or path), including "not stored" and "no text, no line"? [Completeness, Spec §FR-003]

## Requirement Clarity

- [x] CHK006 Is "used" defined by named moments (applied, kept as a candidate) and are non-uses (saved elsewhere, hidden, copied) excluded explicitly? [Clarity, Spec §FR-006, Clarifications]
- [ ] CHK007 Is "brought back" defined precisely: which answer (the newest unused), where (the answer area), and what the status line says with more than one? [Clarity, Spec §FR-007]
- [x] CHK008 Is "beside the call record" made concrete (folder name and place) without leaving room for a second store? [Clarity, Spec §FR-001, Clarifications]

## Requirement Consistency

- [ ] CHK009 Do the failure-path requirements agree with the coordinator's limit (nothing thrown away, closing asks) and with the existing answer-area texts? [Consistency, Spec §FR-005, contracts/answer-file.md]
- [x] CHK010 Does the order of a send in the contract agree with MG-4776's order (store between the provider call and the closing line)? [Consistency, contracts/answer-file.md]
- [x] CHK011 Do FR-007's "after MG-4716's notice and status text" and MG-4716's own status-line rule agree? [Consistency, Spec §FR-007]

## Acceptance Criteria Quality

- [x] CHK012 Can SC-001 (1 of 1 brought back, 0 requests after the restart) be judged from a test log alone? [Measurability, Spec §SC-001]
- [x] CHK013 Is AC-3 turned into planted faults with a named red test for each? [Measurability, Spec §SC-003, plan.md Plants]

## Scenario and Edge Case Coverage

- [ ] CHK014 Is the kill between the stored file and the closing line covered, including how MG-4716's notice treats that call? [Coverage, Spec §US2 AS6, Edge Cases]
- [x] CHK015 Are an unreadable stored file, a missing or unmakeable `replies` folder and a failed rename each given an outcome? [Edge Case, Spec §Edge Cases]
- [x] CHK016 Is read-only opening covered (shown, nothing written)? [Coverage, Spec §US2 AS5]
- [x] CHK017 Is the New song with AI window (a song only in memory) covered, including that nothing brings its answers back? [Coverage, Clarifications]

## Privacy and Money

- [x] CHK018 Are where the text lies, how long it stays, how it is deleted and its absence from archives and backups each stated? [Completeness, Spec §FR-009, §FR-010, Clarifications]
- [ ] CHK019 Is the guide sentence that becomes untrue named, and is the owner's yes required before a new sentence joins? [Compliance, Spec §FR-011, contracts/answer-file.md]
- [x] CHK020 Is it stated that nothing in the feature sends, resends, books or settles, and that opening writes nothing? [Completeness, Spec §FR-007, §FR-008]

## Dependencies and Assumptions

- [x] CHK021 Are MG-4716, MG-4776 and MG-5240 named as the base, and MG-4803 as a neighbour whose lines this feature doesn't write? [Dependency, Spec §Assumptions, research.md §7]
- [x] CHK022 Is the choice of the folder beside the record over MG-4802's kept-plans folder justified? [Assumption, research.md §2]

## Notes

- `/speckit-implement` reads these boxes and does not change them.
