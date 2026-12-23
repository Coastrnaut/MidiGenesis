# Research: MG-4123

## R1 Where the fitted words live
- Decision: `Composition::metadata["lyric.track.<id>"]`, a JSON text `{"words": TEXT, "events": [[tick, "syllable"], ...]}`.
- Rationale: metadata is saved with every version (score.cpp:207/:419) and is not part of MGL; MGL must not change.
- Alternatives: a new field on Track (changes the score format and its hashes); MGL text events (grammar change, refused
  by the brief).

## R2 Version kind
- Decision: commit as the person's edit through `inv.service.commit` with `ws::envelopeWithScore` (the `commitScore`
  pattern of src/cli/studio/studio_edit.cpp:291-313); `--base-revision` required unless `--dry-run`.
- Alternatives: a proposal (`part add` pattern); refused: the words are typed by the person, nothing is generated.

## R3 Lyric event text
- Decision: the syllable text as parsed (no stress mark, no added hyphen). `parseLyric` keeps no word ends
  (LyricSyllable has text and stressed only), so a join would be a guess.
- Alternatives: add a word-end flag to LyricSyllable; refused: it changes `operator==` of a type that existing checks
  compare.

## R4 Event placement
- Decision: one FF 05 per set syllable at its group's first note start, on the part's own track; the writer's sort puts
  metas before the note-on of the same tick.
- Alternatives: the conductor track (DAWs show lyrics per track; refused).

## R5 Left-out syllables
- Decision: the setter sets the first min(S, N) syllables; the rest are named in order from the parsed lyric.

## R6 Stale entry after notes change
- Decision: the entry keeps its ticks; the exporter writes an event only for a tick where the part still has a note
  start, and the fit report on the next fit replaces the entry. A stale event is dropped, never moved (no guessing).
