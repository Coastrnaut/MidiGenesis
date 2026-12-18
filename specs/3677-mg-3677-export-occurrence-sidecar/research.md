# Research: MG-3677

## R1 Mapping score notes to MIDI messages
- Decision: per lane, group the score's notes and the file's note events by (onset, pitch) and pair them by rank in
  stable order, as MG-3649's edit trace already does; note-on and note-off message ids come from a walk of every
  message of the track, paired first-in first-out per (channel, pitch), zipped with midi::noteEvents by note-on order.
- Rationale: one rule shared with the trace keeps the ids joinable; ranks are deterministic.
- Alternatives: carrying ids through the SMF writer (changes the writer and its goldens; rejected).

## R2 Logical id
- Decision: "L" + 16 hex of sha256(root chart sha256 \x1f expanded occurrence key); inherited along the lineage.
- Rationale: the occurrence key is structural (event, placement, repeat, part), not pitch or time; the root separates
  songs and revisions.
- Alternatives: random ids (not reproducible); hashing pitch and onset (forbidden by the acceptance).

## R3 Lineage rule
- Decision: (1) trace occurrences that are changed, reverted or trimmed carry their before note's id to the after note;
  (2) a note whose events id appears in the previous sidecar and is not the before id of a removed, changed or trimmed
  occurrence keeps that row's id; (3) everything else is new. A logical id given twice is refused.
- Rationale: unchanged notes are not listed in a trace (only counted), so identity of the events id within the recorded
  lineage carries them.
- Alternatives: requiring the trace to list unchanged notes (changes mg.edit.trace/1; rejected).

## R4 Trace version markers (MG-3649 amendment)
- Decision: `matcher` {schema "mg.edit.pair/1", mode "index" | "events-pair"} (open object, MG-3676 adds fields) and
  `id_scheme` {schema "mg.occurrence.id/1", logical null}; agreed with slot-2 on 17 Dec.
- Rationale: additive, schema stays /1.

## R5 Source span
- Decision: from the trace's placement "s<section>.l<statement>.p<position>": the statement's first and last line in
  the chart; derived notes have their root's span (a derivation records no line).
