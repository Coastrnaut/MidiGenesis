# Research: MG-3557

Read in the code on 2026-12-13, before any change.

- **Cause 1**: in `mergeEnvelopes` the notes step runs before the removal of tracks. A note that is missing in the incoming version and
  unchanged here is taken out at once. Then the track turns out to be changed, and the conflict is raised for what is left of it.
- **Cause 2**: the value of a track conflict is the track without notes. `applyMergeValue` creates an empty track from it. Only notes
  with their own conflict come back.
- **Cause 3**: when only notes were changed in the other version, the track itself equals the base. So there is no track conflict, and
  taking one of the notes fails with `ws.merge.track`.

## D1: one conflict for the whole track

- Decision: the notes of such a track get no conflict of their own.
- Rationale: answers for single notes of a track that may not exist cannot all be followed. One question is also what a person means.
- Alternatives: keep the note conflicts and repair the track afterwards (rejected: "keep the track, take the removal of note 3" would
  still lose notes when the person presses the default for one and not for the other).

## D2: the notes come from the stored versions

- Decision: the answer copies the track from the base, current or incoming version, which the prepared merge holds since MG-2232.
- Rationale: no second copy of the notes in the conflict; the JSON of the conflicts does not change.

## D3: numbers of notes

- Decision: when the number of a returning note is in use, the returning note gets a new one, unless the same note is there only because
  the merge left it where it was before the split (the returning version moved it into this track). Then it moves.
- Rationale: FR-007; no note replaces another one.

## D4: "changed" includes notes that were taken away

- Decision and reason: see the first clarification in spec.md. This is the one case that had no question before.
