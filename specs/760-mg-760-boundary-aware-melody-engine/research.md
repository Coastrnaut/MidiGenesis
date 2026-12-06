# Research: MG-760

## R1 Where the boundary step runs
- Decision: a generator function called by the MGL compiler per lead ENGINE cell, after MG-673's cadence step.
- Rationale: the compiler owns the FormCue and the cell span; engines run inside the registry and would need a new
  parameter for every lead engine (changing their catalogs and hashes).
- Alternatives: a new engine id (rejected: the mode must apply to the plan's own engines, selected by flag).

## R2 Closing tone
- Decision: cadence cue targets at the cell end, else the tonic; nearest in register; held to the cell end.
- Rationale: phrase-final tonic arrival and lengthening are the standard closure cues (Huron 2006, Sweet
  Anticipation, ch. 9; Narmour 1990 closure); they use only plan information.

## R3 Held-out check
- Decision: CMake script scanning generator sources for a fixed list, with an existence check and a planted self-test.
- Rationale: C++/CMake tooling rule; a fixed list with existence check cannot rot silently.
