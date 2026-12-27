# Requirements Quality Checklist: MG-1564 roll interaction

**Purpose**: Check that the axis rule, the locked-note reach and the finding open are defined, bounded and testable.
**Created**: 2026-12-23
**Feature**: [spec.md](../spec.md)

`[x]` means a reviewer judged the requirement-quality item met. It says nothing about implementation. `/speckit-implement` reads these markers but never changes them.

## Axis rule

- [x] CHK001 Is the axis decision quantified (distance, tie rule) and fixed for the whole drag? [Clarity, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:19-20: first 6 px, tie goes to time, never decided again
- [x] CHK002 Is the relation to today's Shift constraint stated, including why it lets pitch drift? [Consistency, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:19: Shift is judged anew on every move, 'which is how pitch can drift today'
- [x] CHK003 Are the option's name, default and where it is kept specified? [Completeness, Spec §Clarifications, Contract] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:19 and the contract: name, More menu, off at each start, not saved
- [x] CHK004 Is a drag released before the axis distance addressed? [Edge Case, Spec §Edge Cases] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edge spec.md:61

## Locked-note reach and refusals

- [x] CHK005 Is "reach" defined for locked notes (order, status text, selection state)? [Clarity, Spec §Clarifications, Plan §Design 2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:21 and plan Design 2: order, status text, empty selection
- [x] CHK006 Are the refusals for edit keys on a locked stop named by code, and consistent between spec and plan? [Consistency, Spec §Clarifications, Plan §Design 2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:21 and plan Design 2 name the same three codes; they exist in src/pianoroll/edit.cpp:174-175
- [x] CHK007 Is the dense passage of the test described (bars, chord size, locked chord, late notes)? [Measurability, Spec §US2] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US2 (spec.md:41)
- [x] CHK008 Is the change to the MG-419 cursor order named as a behaviour change with what a different ruling would need? [Assumption, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:88

## Finding open

- [x] CHK009 Is the track that becomes active specified for a finding on two tracks? [Clarity, Spec §Clarifications] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:22: the track of the first note
- [x] CHK010 Is "scrolls to its bar" defined for a pair that does and does not fit the view? [Clarity, Plan §Design 3] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): a bar wider than the view and two notes further apart were not settled; plan Design 3 now says the first note is in view, as the code does (pianoroll_raster.cpp:1905-1921); open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): plan.md:24 settles both: no zoom change, the bar in view, and "when the bar or both notes do not fit, the first note is in view".
- [x] CHK011 Are locked or hidden first-note tracks and missing notes covered? [Edge Case, Spec §Edge Cases, Plan §Design 3] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): edges spec.md:60,64-65 and US3/AC2

## Plants, user's way, cited ACs

- [x] CHK012 Does each new test have a planted fault named with the scenario it must fail? [Measurability, Spec §US1-3] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): US1/AC4, US2/AC4, US3/AC4 each name the scenario that fails
- [x] CHK013 Does each test go through the user's way rather than an internal call only? [Coverage, Spec §FR-004] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): FR-004 (spec.md:73) and plan Testing: three programs through the main window
- [x] CHK014 Is the cited test for AC-1/AC-2 named with its registration? [Traceability, Spec §What is there] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:10; backlog.cap_0192.ac03 is registered (tests/qt/CMakeLists.txt:1110 now) and passed in gate 1 (#1921)
- [x] CHK015 Are the existing tests that must keep passing listed? [Completeness, Spec §SC-002] -> wrong, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): SC-002 did not name the third file and let only the note order change, though the MG-1565 refusal test changed too; SC-002 now names tests/gui/test_layered_roll_interact.cpp and the refusal that goes; open for a second look -> right, second-look reader (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-second-look-verdicts.tsv): SC-002 (:86) names the three files (all three exist) and the one refusal that goes.
- [x] CHK016 Is the proposed split stated with sizes against the 3-hour rule? [Assumption, Spec §Assumptions] -> right, reader TT (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-tt-verdicts.tsv): spec.md:89

## Notes

- Items stay open for the reviewer.
