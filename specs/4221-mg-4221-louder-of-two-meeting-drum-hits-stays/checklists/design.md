# Design Checklist: The louder of two meeting drum hits stays

**Purpose**: Check that the requirements for the header line, the meeting rule, the note, the rules versions and the unchanged
charts are complete, clear and consistent
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

**Note**: `[x]` means that a reviewer who did not write the spec judged the requirement's wording as met. It says nothing about the
code. The author leaves every box open.

## Requirement Completeness

- [x] CHK001 - Is it stated where in the chart the line is read, in which dialects and in which chart versions? [Completeness, Spec §FR-001] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-001 spec.md:132-133: header, before the first PAT or SECTION, both dialects, every chart version.
- [x] CHK002 - Is it stated what happens with another word, no word, a second line and a line after the first pattern? [Completeness, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:120-121: another word or none is an error, twice counts once, a later one is an unknown line.
- [x] CHK003 - Are the lanes to which the rule applies named for both dialects? [Completeness, data-model.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): data-model.md:14-15, both lists.
- [x] CHK004 - Is it stated what must not change when the line is written? [Completeness, Spec §FR-004] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-004 spec.md:138-139: random draws, other notes, melody lanes, controllers, hits that do not meet.
- [x] CHK005 - Are all parts of the note named: lane, drum, section, bar, step, lines and loudness? [Completeness, Spec §FR-006] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-006 spec.md:141-143 with US3/1 (105) and contracts/chart-hits.md:15-24.

## Requirement Clarity

- [x] CHK006 - Is "place" defined so that two readers find the same tick, with rounding and the song's start? [Clarity, Spec §Key Entities] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:37-38 (a tick, rounded down, never before the start) and Key Entities 160.
- [x] CHK007 - Is "loudest" defined as the written loudness, with the order of `vel=`, `fade=` and the spread? [Clarity, Spec §Clarifications] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:36-37 and 162: after `vel=` and `fade=`, before the spread.
- [x] CHK008 - Is the choice at equal loudness one fixed rule that doesn't depend on SEED? [Clarity, Spec §FR-002] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-002 spec.md:136 and 37: the hit placed first; SEED has no part in it.
- [x] CHK009 - Is it clear that a TAKE note stays also when it is the softer one, and what the note says then? [Clarity, Spec §FR-003, FR-006] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-003 spec.md:137, US3/4 (108-109) and the wording in contracts/chart-hits.md:20-21.
- [x] CHK010 - Is it clear for which SEED the note counts? [Clarity, Spec §FR-006] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-006 spec.md:143: the chart's own SEED.

## Requirement Consistency

- [x] CHK011 - Do the spec, the data model and the contract give the same meeting rule? [Consistency, Spec §FR-002, data-model.md, contracts/chart-hits.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): Same drum, same drum lane, same tick after swing and `late=`, before the shift: spec.md:31-32 and 134-136, data-model.md:14-20; the contract points to the data model.
- [x] CHK012 - Does every point of research's ruling (a, b, c and the five tests) have a requirement that says the same? [Consistency, Spec §Clarifications] -> undecidable, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv); reader VV (second look) called it wrong against the ruling copy C:/GIT/MidiGenesis-tmp/big-gate-1223/mg4221-ruling-copy.md. Added as the lead decided: "Nobody removes the line or takes another program to get a value" (ruling b), "The CHART never reads the note" and the same rules for the skipped LAYER in FR-007 (ruling a), and MG-4301 named for the second ruling. Stays open (lead) -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): The points I missed are there: FR-007 (:150) \"The CHART never reads the note\" and the LAYER sentence, the Assumptions (:192-194) \"Nobody removes the line or takes another program\" and MG-4301. Clarification :35 (\"the remark names both\") fits FR-006, because it speaks of the case \"also when the other hit is louder\". Compared with my earlier reading of the ruling; the lead keeps the box.
- [x] CHK013 - Is the reading of the ledger's "same written step" as "same place" stated, and is it consistent with the wanted flam? [Consistency, Spec §Assumptions] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:186 and US1/4 (64): a flam through `late=` is not one place.
- [x] CHK014 - Are the severity of the note and the unchanged counts, exit codes and strict result consistent? [Consistency, Spec §FR-007] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): A note (spec.md:25-26) and FR-007 (144-147) agree; US2/2 has the same.
- [x] CHK015 - Is the rule that no text asks for the line consistent with the format reference that describes it? [Consistency, Spec §FR-009, contracts/chart-hits.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-009 (spec.md:151-155) forbids asking; contracts/chart-hits.md:10-11 says the reference only describes the line, and docs/mgl/chart.md:335-342 does that.

## Acceptance Criteria Quality

- [x] CHK016 - Can each success criterion be measured with a number or a byte comparison? [Measurability, Spec §SC-001 to SC-007] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-001 to SC-007 (spec.md:170-179): shares, 0 differences, byte comparisons.
- [x] CHK017 - Is the planted fault for the louder-hit test named? [Acceptance Criteria, Spec §SC-001] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): SC-001 spec.md:170-171: today's rule planted.
- [x] CHK018 - Is it stated which program's MIDI the unchanged charts are compared with? [Measurability, plan.md, research.md] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): research.md:4-5 names the read-only build of 9ad061f557; plan.md:47 says the hashes come from the program before the change.

## Scenario and Edge Case Coverage

- [x] CHK019 - Are more than two meeting hits, repeated patterns and hits over a section line covered? [Coverage, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:113-116.
- [x] CHK020 - Is it stated what happens to hits that are close but not at one place, and that this stays an open point? [Coverage, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:118-119.
- [x] CHK021 - Is it stated how records of each older rules version, and of an unknown one, are proved again? [Coverage, Spec §FR-008] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-008 spec.md:148-150.
- [x] CHK022 - Is it stated what an older program does with the line? [Coverage, Spec §Edge Cases] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:122-123.
- [x] CHK023 - Is the joining of a reply whose header holds the line covered? [Coverage, Spec §FR-010] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): FR-010 spec.md:156.

## Dependencies & Assumptions

- [x] CHK024 - Is the base branch with its rules versions named, and the fact that this feature lands after it? [Dependency, Spec §Assumptions] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:188-189.
- [x] CHK025 - Is it stated that the archive comparison runs outside the repository and that only counts are kept? [Assumption, Spec §Assumptions] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:185.
- [x] CHK026 - Is the effect on the locked CHART reading stated? [Assumption, Spec §Assumptions] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): spec.md:187.
- [x] CHK027 - Which public page names this behaviour, and does it change with this feature? [Completeness, Gap] -> right, reader SS (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-ss-verdicts.tsv): plan.md:83 names both pages and they say it: docs/mgl/chart.md:305, 319-322 and 327-342, docs/cli/README.md:299-300.
