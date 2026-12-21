# Research: MG-3827

## How does the proposal get stored?

- **Decision**: `storeCandidate` with the origin `melody.harmonize`, as `evolve.refine_keep` does.
- **Rationale**: a plan transaction cannot add a track or chords from notes; the plan language has no "chords under this melody".
- **Alternatives considered**: writing a HARMONY block and a CHORDS track into the plan (the compiled notes would differ from the command's, against FR-002).

## What happens to the chord track when the candidate is changed later?

- **Decision**: say in the answer that the track lives in the notes, not in the plan.
- **Rationale**: plan transactions edit the notes in place by track name, so the track stays; compiling the plan text again gives a song without it.

## Which lock check?

- **Decision**: the command's protected spans inside the shared step, then `checkLocksBeforeSaving` on the result, as for every candidate.
- **Rationale**: same notes as the command, and the session rule of MG-3558 holds.

## Role tool subsets

- **Decision**: not added to any role of the studio.
- **Rationale**: the subset is part of what is sent to a provider and has at most 20 tools; a change there is a feature of its own.
