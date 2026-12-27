# Non-chord Class Requirements Checklist: MG-3380

**Purpose**: Review the requirements for non-chord tone classes before tasks
**Created**: 2026-12-22
**Feature**: [spec.md](../spec.md), [plan.md](../plan.md), [contract](../contracts/non-chord-classes.md)

`[x]` means a reviewer judged the requirement text sound; it says nothing about the implementation.

## Definitions

- [x] CHK001 Are "step", "strong", "prepared", "previous note" and "next note" defined in measurable terms? [Clarity, Spec §FR-002, Clarifications Q1, Q3] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (step 1 or 2 semitones, strong beat), spec.md:25-26,30
- [x] CHK002 Is the rule order stated so each segment gets exactly one class? [Completeness, Spec §FR-002, research R2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:118): fixed order, first match counts; the one exception is the fault at CHK004
- [x] CHK003 Is it defined which chord a resolution note is judged against? [Clarity, Spec §FR-002 item 1, Gap] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:118) items 1 and 4, spec.md:38-39
- [x] CHK004 Is the later-segment rule (only suspension or unexplained) stated? [Clarity, Clarifications Q2] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 and the clarification said a later part is a suspension or unexplained, the edge case let it take the class before when the chord is only written again; now one rule (lead 2026-12-23: the same chord written again is no change; one class only) at the head of FR-002 and "under a new harmony" in the clarification; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): One rule now: clarification :27-29 "under a new harmony", :40-42, head of FR-002 (:125-126), edge case :108-109, contract last line: all the same.

## Classes and flags

- [x] CHK005 Does each class have a fixed reason text and a stated resolution field? [Completeness, plan Design, data-model] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): plan Design 'Reasons', data-model.md
- [x] CHK006 Is the flag rule stated for every class, and the per-track counts defined with all keys? [Completeness, Spec §FR-003, §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-003 (spec.md:133), FR-004 (spec.md:134)
- [x] CHK007 Are "accented" passing and neighbour tones defined? [Clarity, Spec §FR-002 items 2-3] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-002 (spec.md:118) items 2 and 3
- [x] CHK008 Are the unclassified common-practice figures named as out of scope with their outcome? [Scope, Assumptions, research R1] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:161-162, research.md R1

## Edge cases and consistency

- [x] CHK009 Are missing neighbours, overlapping notes, uncovered segments, chord tones and unresolved suspensions defined, consistently across spec, data-model and plan? [Edge Case, Consistency, Edge Cases, data-model] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edges spec.md:99-109, data-model.md (key absent) and plan Tests agree
- [x] CHK010 Is it stated that MG-3375's fields and the default output do not change, and that MCP gives the same keys? [Consistency, Spec §FR-005, §FR-006] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-005 (spec.md:137), FR-006 (spec.md:139), SC-004 (spec.md:155)

## Fixtures and scope

- [x] CHK011 Are fixtures A, B, the walking bass and the root-fifth bass exact (chords, metre, pitches, beats, tensions)? [Measurability, US1, US2] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): fixtures A and B named no metre; "4/4" added; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): Fixture A and B (:70-72), US1-4/5 and the two basses (:91-93) each name metre, chords, tensions, pitches and note lengths.
- [x] CHK012 Are the plan's extra cases (accented, neighbour, appoggiatura, unresolved) exact enough to have one answer? [Measurability, plan Tests] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): plan Tests: each case gives one class
- [x] CHK013 Are the three planted faults named with the observable that catches each? [Measurability, plan Tests] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): plan Tests: three faults, each with its result
- [x] CHK014 Are the dependency on MG-3375, the relation to MG-1054, the no-metric-row rule and the split traced? [Dependency, Traceability, Assumptions, FR-007, plan Complexity] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:159,163,164, FR-007 (spec.md:140), plan Complexity Tracking

## Notes

- Boxes stay open for an independent reader; the author's review notes follow the review commit.

## Author review (2026-12-22, boxes left open for the reader)

- CHK001: FR-002, Q1, Q3. CHK002: FR-002 order, R2. CHK003: fixed: the resolution is judged against the chord at the
  next note's onset (FR-002 item 1). CHK004: Q2.
- CHK005: plan Design reasons, data-model. CHK006: FR-003, FR-004. CHK007: FR-002 items 2-3. CHK008: Assumptions, R1.
- CHK009: fixed: an uncovered segment had `class` null in data-model and plan but "only non-chord segments carry
  class" in FR-001; now the key is absent on uncovered segments and chord tones everywhere.
- CHK010: FR-005, FR-006. CHK011: US1, US2 (fixture B corrected earlier). CHK012: plan Tests. CHK013: plan Tests.
  CHK014: Assumptions, FR-007, plan Complexity.
