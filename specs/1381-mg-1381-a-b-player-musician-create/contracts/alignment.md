# Contract: switching rules of the A/B player

Core (`midigenesis/export/ab_audition.h`)

- `enum class AbAlignment { BarBeat, ElapsedTime }`, `abAlignmentName` gives "same bar and beat" or "same elapsed time".
- `planElapsedSwitch(to, positionSeconds, playing, target, originSeconds, loopStart, loopEnd)` gives an `AbSwitch`:
  1. start from `positionSeconds` (never below 0);
  2. not after the last note's end of `to`: the sentence ends with "that is the end of B";
  3. not before `originSeconds`: "the start bar";
  4. when `loopEnd > loopStart` and the result is outside `[loopStart, loopEnd)`: `loopStart`, "the start of the loop".
- Sentence: `Switched to B at 10.0 s, bar 7 beat 1 (playing)`, followed by `; moved to <limit>` when a limit applied.

Controller: `setAlignment(AbAlignment)` and `alignment()`. `load`, `stop`, `cancel`, `setStartBar` and `switchTo` never
change the value. `setAlignment` sends the state-changed signal and touches no playback.

Panel: list `abAuditionAlignment`, label "Keep when switching (&Z)", entries "Same bar and beat" and "Same elapsed time".

Tests: `gui.ab_audition.alignment_mode_kept_on_return` (the acceptance test) and the slots for the three limits.
