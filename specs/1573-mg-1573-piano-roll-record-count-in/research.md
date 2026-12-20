# Research: Record with a count-in

## Click sounds
- Decision: GM percussion wood blocks (76 accent, 77 other beats) on channel 10; drums add kick 36 on beat 1 and closed
  hi-hat 42 on eighths. Rationale: present on every GM device, distinct from typical drum parts. Alternatives: a
  dedicated metronome sample (rejected: the studio has no audio click path).

## Dropping count-in notes
- Decision: an opt-in start mode in TakeCapture that ignores a note-on before the origin and its matching note-off.
  Rationale: keeps MG-522's default ("before the origin counts as at the origin") byte-identical for existing callers.

## Placement
- Decision: unchanged takeToNotes from the record position; accuracy measured against the intended beats with a
  sixteenth grid and up to 20 ms jitter (20 ms is 19 ticks at 120 BPM, under a sixteenth's 120 ticks).
