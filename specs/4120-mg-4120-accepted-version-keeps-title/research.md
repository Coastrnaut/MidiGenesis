# Research: MG-4120

## R1 Title rule
- Decision: the key's rule through `takeWhole` (the re-check's fix suggestion).
- Rationale: one rule for all song-wide parts; `both_changed`/`outside_scope` reasons exist and the doors show them.
- Alternatives: always take the draft's title (would overwrite a song the person renamed); never take it (today's fault).

## R2 Metre of an empty song
- Decision: take the other version's metre only when the current song has no note and the merge covers the whole song.
- Rationale: MG-3563 leaves the metre out because changing bar lines would move existing music; with no notes nothing
  moves. Chords and sections of the draft are placed by tick and bar of the draft, which match its own metre.
- Alternatives: always take it (breaks songs with music); never (a 6/8 jig stands in 4/4, the re-check's "related" note).

## R3 Where to test the user's way
- Decision: a CMake script on `midigenesis_ws` (as ws_mg2974_offline_chain.cmake) for create, compose, export of the draft,
  promote with apply and export of main; the title is found in the exported file's bytes (the track-name text event) and
  the 6/8 in its time-signature event (FF 58 04 06 03).
- Rationale: the brief names this flow (docs/cli/README.md, "Composing a song"); the export is the place the person sees.

## R4 Planted fault
- Decision: the core check takes the staged merge, puts the current version's title back into it (today's result) and
  asserts that the title check reports it ("PF-1 today's merge: title Untitled (caught)").
