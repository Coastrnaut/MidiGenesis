# Research: MG-5101

## R1 Where the accepted music goes
- Decision: into the script's draft, through the same merge.
- Rationale: the merge already takes its target as a value (`MergeActionRequest::into`), and the draft starts as the main line's version, so `--base` with that version still fits.
- Alternatives: undo the accept on a failure (writes twice and shows the change to others in between); refuse an accept in an atomic script (takes away what works today when it is the last line).

## R2 When the decision is recorded
- Decision: after the commit, from a list in memory.
- Rationale: an event can't be taken back, and `loadProposals` reads the last one. A program that ends early leaves the proposal waiting, which is the safe side.
- Alternatives: a new event that takes the decision back (a new record, and wrong between the two).

## R3 One new version in the main line
- The runner restores the draft's newest version into the target as one version, as for every other line today.
