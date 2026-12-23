# Research: MG-4148

## R1 Which range

**Decision**: `noteRangeInSong` narrowed by `roleRangeInSong` when they share at least 12 semitones; otherwise `noteRangeInSong` alone; without
an entry for the instrument `roleRangeInSong` as before.
**Rationale**: the check refuses exactly what lies outside `noteRangeInSong`, so a range inside it is never refused. Folding a note by
octaves needs 12 semitones of room. Narrowing keeps a clarinet in the register of winds where that is possible.
**Alternatives**: the instrument alone (a clarinet would go lower than today for no reason); dropping notes outside (loses notes).

## R2 From which step

**Decision**: the whole regeneration of a steered track, so that the engine's first notes lie in the range too.
**Rationale**: a density choice moves no pitch, so a note that the engine wrote outside would stay outside.
**Alternatives**: only in the register and contour step (density alone could still be refused).

## R3 Unsteered regeneration

**Decision**: unchanged. **Rationale**: people get these notes today, and the re-check found refusals there seldom, because the
engine stays near the notes that are there. **Alternatives**: the same range everywhere (other notes for the same seed).

## R4 Lead parts

Both lead instruments (programs 80 and 81) have the range 36..96, the same as the role. A lead with another program has no entry of
its own, so the role counts. In both cases the range is the same number as before; 50 results are pinned from the code before the change.

## R5 The status line

`ContextActionPreview::changing()` is 0 for "refused" and for "no change". The dialog did not distinguish them.
**Decision**: one function of the preview gives the sentence. **Alternatives**: a second label (more to read).
