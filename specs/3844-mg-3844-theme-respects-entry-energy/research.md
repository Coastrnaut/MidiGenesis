# Research: MG-3844

## R1: Drop notes, keep choices
- Decision: keep `themeSections`, `recurTheme`'s inputs and random stream, and the span erase; filter only the
  recurrence notes by the energy of the section their start lies in.
- Rationale: statements at or above the threshold stay identical (FR-002) and nothing outside the quiet sections changes
  (FR-003). In a section below the threshold the theme track has no notes of its own (the per-section loop skips it), so
  the erase there removes nothing new.
- Alternatives: removing quiet sections from `themeSections` (changes the random sequence and so later statements);
  re-choosing the three fill sections (moves the theme); rejected.

## R2: Reproduction of old packages
- Decision: opt-in request switch `themeBelowEntryEnergy` (package key only when true) plus a fallback in `reproduce`
  for requests without the key.
- Rationale: follows the existing "written only when on" pattern, keeps new packages' bytes free of a new key, and old
  packages still reproduce.

## R3: Which section a note belongs to
- Decision: in the engine, the note's start before humanization, against `[barToTick(start), barToTick(start+bars))`;
  in the check, MG-2964's rule (1/8 beat early counts for the next section) after humanization.
