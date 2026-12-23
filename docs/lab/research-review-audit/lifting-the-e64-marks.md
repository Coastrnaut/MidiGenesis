# How the marks on E64's 39 metrics can be lifted (draft, nothing registered)

Group R98, 2026-12-23. This page holds a draft entry. It registers and freezes nothing and lifts no mark. The owner decides on both.
"Ran" = computed or run by this group. "Read" = taken from a file. "Inferred" = concluded, not tested.

## Plan (written before the numbers below)

**Known before the plan (read).** `e64-cause-check.md` (22 December) used all 24 songs: with the track roles kept in the file, none of the
39 metrics moved in 22 songs, and moves remained in main-13 and main-15. Two things stayed open there: the overlap explanation for those two
songs was not tested, and the causes were not given per metric.

1. **Per metric:** from the recorded E64 cells and analyses: which crossing, which songs, the size of the largest move.
2. **Small run**, build 751711186f, at most 3 songs per question, before 08:50, one process at a time:
   - Q1: do the exported notes differ from the plan's notes? (pitch, start, length, velocity, track)
   - Q2: do the moves stop when roles are kept (`--song-marks`)?
   - Q3: in main-13 and main-15, do the remaining moves stop when overlapping notes of one pitch are removed from the plan first?
   - Q4: does the program say that it guessed the melody track when the file has no roles?
3. **Sorting rule, fixed now.** For each metric and each song in which it moved:
   - (a) the control changed something that the metric reads, and the move stops when only that is restored;
   - (b) the move stays although everything the metric reads was restored, or the metric gives a number from a substitute input without
     saying so;
   - (c) the input that changed is one the metric should read, but its card does not name it.
   One metric can have more than one kind. Then all are printed; none is dropped to make the table simpler.
4. **Attack:** three metrics placed in (a) are argued into (b), with the strongest case that the source allows.
5. **Tolerances** in the draft come from number formats and the time grid of a MIDI file, never from the sizes in step 1.
