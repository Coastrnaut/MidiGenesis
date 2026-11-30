# Research: MG-233 Percussion composition

Concepts only; no sampled break, transcription, commercial pattern, MIDI file or recording is used or imitated.

## Sources (register `docs/research/source-register.md`)

- **S086** MIDI Association, General MIDI specifications page (official page; living document). Used for: the existence
  of the GM1 system and its percussion key map. Limitation recorded by the register and repeated here: the program
  and percussion tables were **not** verified from the page; the GM1 document was not obtained. The 17 keys used are
  the widely published GM1 percussion assignments already used by this repository's `gm::` constants and drum styles.
  No claim of verification against the GM document is made; the owner may confirm against the GM1 document.
- **S021** Toussaint (2005) (abstract): onsets on a step grid. Used for: the step representation of patterns.
- General drumming concepts (no specific text relied on): call and response between instruments, tom fills moving
  from high to low drums, fills at phrase boundaries announcing the next phrase with a crash, brush playing as soft
  continuous strokes with swells and accented backbeats, ostinato with additive layering, breakbeat variation as small
  edits around a stable bar.

## Decisions

1. One kit map of 17 keys; every strategy draws only from its documented subset.
2. Phrase structure explicit in the rules (2-bar call/response units, 4-bar phrases), so properties can be checked
   exactly from notes.
3. "Brush-inspired" uses the standard snare key with velocity shaping; GM2/GS brush kits (program changes on the drum
   channel) are a non-goal.
4. Breakbeat variation uses an original base bar defined by a rule over the step count, not a named or sampled break.

Alternatives: extending `generateDrums` styles (rejected: their fingerprints are frozen and they repeat one bar).

## Provenance and licence

Original implementation, MIT; no code or data consulted or copied.
