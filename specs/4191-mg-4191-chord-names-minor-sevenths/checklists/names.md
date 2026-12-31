# Names Checklist: The chord checker names the sevenths it leaves out

**Purpose**: requirement quality of the four names, the unchanged names and tie-break, the kept cadence vocabulary, the
not-applicable detail, the readers list and the tests
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md)

Ownership: `[x]` means a reader judged the requirement text to meet the item; it does not mean the work is done. The
writer leaves every box open.

## Requirement Completeness

- [x] CHK001 Are all four chords defined by root degree, quality and mode, so that none depends on an example? [Completeness, Spec §FR-001, Background table] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK002 Is "every key" stated as a number of cases per chord (12 major keys for vi7, I7, IV7; 12 minor keys for i7)? [Completeness, Spec §SC-001] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK003 Are both ways a chord reaches the checker (played notes and chord-map spans written with a chord symbol) covered by requirements? [Completeness, Spec §FR-001, §FR-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK004 Is it stated what happens to a chord-map span that already carries a written Roman numeral equal to one of the four? [Completeness, Spec §Clarifications, Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK005 Does the plan list every reader of the names and of the cadence results, each with what changes for it, before any code task? [Completeness, Spec §FR-007, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Requirement Clarity

- [x] CHK006 Is the spelling of each name fixed exactly ("vi7", "I7", "IV7", "i7"), with the convention it follows? [Clarity, Spec §Background, Research R1] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK007 Is "detail" defined as the name alone, with the rule for which span names it when both are among the four or only one is? [Clarity, Spec §FR-003, Research R5] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK008 Is "the chord chosen is the same" defined by named fields (root, quality, pitch classes)? [Clarity, Spec §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK009 Is "status labelled" tied to the label's existing three statuses, with the four moving from unknown to labelled only? [Clarity, Spec §FR-001, Data model] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Requirement Consistency

- [x] CHK010 Do FR-001 (status labelled) and FR-004 (not judged) agree that a labelled chord can still be outside the cadence vocabulary? [Consistency, Spec §FR-001, §FR-004] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK011 Does SC-003 ("the only changed output is the detail") agree with the plan's readers table for every reader? [Consistency, Spec §SC-003, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK012 Is the cadence vocabulary quoted in the spec the same as in the frozen definitions? [Consistency, Spec §Background] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK013 Do the edge case "C E G A read as A C E G" and FR-005 (tie-break by present names) agree for that input? [Consistency, Spec §Edge Cases, §FR-005] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Acceptance Criteria Quality

- [x] CHK014 Can AC-1 be checked by counting (48 of 48 named) against a stated before-count (0 of 48)? [Measurability, Spec §SC-001] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK015 Can AC-2 be checked over a closed set (every entry of the present table in 12 keys)? [Measurability, Spec §SC-002] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK016 Is AC-3's "listed first" made checkable (the plan's readers table exists before code, and T001 records the before-state)? [Measurability, Spec §FR-007] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Scenario and Edge Case Coverage

- [x] CHK017 Is the person's way named with the exact command and options that show the name? [Coverage, Spec §US1 scenario 4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK018 Is a tie case named in which a newly named chord competes with a present-named one? [Coverage, Spec §US2 scenario 2] (wrong at f56b42623f (C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md): C and E alone is no tie of the four; D F A C E over F (ii7 against IV7) put in US2 sc. 2, research R3 and T007; the test ac02 still needs that case (builder); second look wanted: repaired in the reader's words (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md), open for a further look) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:97-99 names the tie (D F A C E over F: ii7 against IV7) with today's winner; research.md R3 and tasks.md T007 have the same case.
- [x] CHK019 Are unsupported modes, I7 in minor, other sevenths and other unknown chords each given an outcome? [Edge Case, Spec §Edge Cases] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK020 Is the case of a phrase end with one of the four and an unrelated unknown chord (for example bVII) given a detail rule? [Edge Case, Spec §FR-003] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Tests and Planted Faults

- [x] CHK021 Does each acceptance criterion have a planted fault behind a switch named in the requirements (present table, tie-break with new names, wider vocabulary)? [Coverage, Spec §FR-008, §SC-004] (wrong at f56b42623f (C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md): the switches were taken out in 7eab5254b2; FR-008, tasks, plan and quickstart now say a planted fault kept as a patch; second look wanted: repaired in the reader's words (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md), open for a further look) -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-008 spec.md:137-139 names three planted faults, one for each criterion, and SC-004 asks that each makes a test fail; they are patches now, not switches.
- [x] CHK022 Is at least one test required on the person's way (the theory check command) rather than only in the core? [Coverage, Spec §US1 scenario 4] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Dependencies and Assumptions

- [x] CHK023 Is the assumption that no metric reads the not-applicable detail stated and tied to a check in the plan? [Assumption, Spec §Assumptions, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)
- [x] CHK024 Is the removed seam code-hash check (governance.r6_seam_contract_frozen) recorded with what that means for the file's hash? [Dependency, Plan §Readers] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f) -> (reader acac, 2026-12-23: undecidable: a plan and test fact, not spec text; left open) -> (independent reader, 2026-12-30: yes, the last row of the readers' table in plan.md says it, C:/GIT/MidiGenesis-tmp/closeout/reads-g34d.md, block 1, kept as reads-g34d-block1.md, sha256 e95547ca30, read at cd0451833d)
- [x] CHK025 Is adding the four to the cadence vocabulary recorded as out of scope with the reason (a value change, a later version)? [Scope, Spec §Out of scope, Research R2] (reader II, C:/GIT/MidiGenesis-tmp/rechecks/read-ii-studio.md: right at f56b42623f)

## Notes

- `/speckit-implement` reads these boxes and does not change them.
