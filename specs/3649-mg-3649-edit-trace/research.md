# Research: MG-3649

## R1 Occurrence id
- Decision: the occurrence id is the `events` MIDI id (`midi::noteEventId`: track name, onset, pitch, occurrence) of
  the before note, or of the after note for an added one.
- Rationale: the brief asks for one stable id joining four schemes without a fifth. The MIDI id is already public
  (`midigenesis events`) and is computed from bytes, so any reader can recompute it.
- Alternatives: a new hash of lane, section and trace key (a fifth scheme; rejected); the review event id (needs the
  scope digest and does not exist for added notes; rejected).

## R2 Pairing
- Decision: chart-morph pairs by its own input index (exact). chart-write and chart-replace use `midi::pairEvents`
  (exact id, register, pitch, onset move of 1-2 ticks). The unresolved notes are listed as removed and added with
  paired false.
- Rationale: the morph knows the pair; a write supplies new text with no index, and the events pairing is the
  repository's single definition (coverage.py mirrors it).

## R3 MG-3595 trace key
- Decision: `toComposition(song, doc, &traces)` gives the trace per note id. Section notes are matched to their
  composition note by lane and tuple (start, duration, pitch, velocity), in order.
- Note: the composition is the pre-trim score; a same-pitch trim at write time shortens the MIDI note. The MIDI id does
  not use the duration, so the join by onset and pitch still holds.

## R4 Scope index
- Decision: the before notes are those of the lane whose onset lies in the section and which do not straddle its end,
  sorted by (start, duration, pitch, velocity). This is chart-extract's order, so index i is `request.notes[i-1]`.

## R5 accept.py rule hashes
- Finding: accept.py's rule hashes cover accept.py and review_evidence.py. Editing review_evidence.py would change
  every binding's constants.
- Decision: embed the trace in chart_review.py (which builds the review blocks) and count it in coverage.py. Neither
  file is hashed.

## R6 MCP output schema
- Decision: add `edit_trace` as an optional object property on chart.write; chart.morph inherits it. Refresh the MCP
  catalogue golden if the listing includes output schemas.
