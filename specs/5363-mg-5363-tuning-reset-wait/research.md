# Research: MG-5363

**R1. Where the check looks.** Read in `src/midi/tuning_table.cpp` at b8f8474f4c: `otherSounds` compares with `n->end`, `ownOverlap` too, and
`resetAt` is worked out after both. `resetAt` depends only on the notes of the part, not on the channel.
- Decision: work out `resetAt` first and compare with it.
- Rationale: it is the time until which the key's tuning is in force.
- Alternatives considered: restore earlier (retunes the part's own later note while it sounds); a second report item (more words, and the note
  still sounds wrong).

**R2. Does the own-part check change anything else?** `holding` has the notes with a bend and the notes that were tuned by key before. The latter
start no later than the note at hand, so a later limit makes no difference for them. A note with a bend that starts during the wait would get
its bend and the key tuning together.
- Decision: the same limit for both checks.

**R3. Can two parts still get into each other's wait?** During a wait at least one note of the part sounds on the key at every time (the wait is a
chain of overlaps). So a second part's note in that wait is found from both sides, whichever part is written first.

**R4. Versions 2 and 3.** `src/midi/smf.cpp` cuts same-key overlaps before the tuning is applied, for every version but 1. So `resetAt` is the
note's end there and both conditions are the same as before.
