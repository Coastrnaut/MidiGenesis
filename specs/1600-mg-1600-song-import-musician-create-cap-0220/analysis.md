# Analysis: MG-1600

## 2026-12-13

Checked again after the code was written.

Checklist: 8 of 8 items in import.md and 16 of 16 in requirements.md read against the spec and the contract; all are
met, no tick changed. CHK002 holds for everything that changes notes. The contract names neither a clef in K: or V:,
nor the line continuation, nor the spacer y; all three are common in real ABC files, so the convergence looks at what
the reader does with them.

Analysis: FR-001, FR-002, FR-003 and FR-007 T003; FR-004 T005, T006; FR-005 T004; FR-006 T007; FR-008 T013, T014;
SC-001 to SC-003 T009, SC-004 T015. 8 of 8 requirements have a task and every named file exists. The plan's technical
context still names only the loader's limits; the limits of phase 6 stand in the contract. 0 critical, 0 high, 0
medium, 1 low.

Converge: 8 requirements, 5 scenarios and 4 edge cases read in abc_reader.cpp, note_import.cpp and the test. Four
gaps, all closed, and the first three gave wrong music without a word: a repeat after a double bar started too early;
a second ending closed with a repeat sign was played twice; a line that begins with G:| was taken for a field and its
note lost; a spacer with a width (y20) was refused. Known and left: text after a blank line is still read as part of
the tune, and a rest at the very end of a tune does not lengthen the song. No real ABC file from outside has been
tried, and nothing was run.

After the second read (amendments/001.md): a new first ending did not end the second ending, so its repeat sign was
lost; and a line that starts with z:| was still taken for a field. Both are closed, with one case per rule. The compiled
program imported the fourteen small tunes of the cases by hand and wrote the expected notes in order. No test was run.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. Covered before: FR-001,
FR-002, FR-003 and FR-008 in note_import_check, FR-006 in cli.mgl_import. Missing until today, now added: FR-004 unit
length without L:, keys and modes, accidentals over a bar line and in another octave, lengths with a slash, broken
rhythm to the left and doubled, a tuplet with its numbers, key and unit length changed in the tune, inline voices,
metre signs, three forms of a tempo, left-out content with its count for decorations, grace notes, slurs and words
(only chord names were tested), and the refusals of a second tune, a tempo change, M:none, listed accidentals and a
third ending; FR-005 title, tempo, key and role, the defaults without them, and the chord labels and phrase ends that
are left out with a count; FR-007 the same input twice. 'Existing commands stay the same' has no test of its own: the
import is a new sub-command. No fault in the code was found by reading. Written, not run.
