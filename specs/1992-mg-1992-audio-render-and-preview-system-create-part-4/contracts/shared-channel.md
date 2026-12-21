# Contract: the active program of a note

For every note start in a render, with `ch` the channel it is played on:

- the program last set on `ch` is the note's part's program at that time (its own, or its latest program change);
- a drum part's note is on a channel whose bank is the drum bank;
- the number of note starts is the number of notes of the heard parts.

`audio.shared_channel_programs` prints `shared_channel_programs_check: OK`, or the first note that breaks a rule with part,
key, time, expected and active program.
