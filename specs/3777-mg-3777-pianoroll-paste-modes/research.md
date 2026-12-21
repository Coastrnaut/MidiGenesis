# Research: MG-3777

- Decision: two new edit kinds rather than a sequence of edits. Rationale: one NoteEdit is one sink submit and one
  undo step everywhere (legacy history and workspace bridge); a sequence would need a transaction API the sink does
  not have. Alternative: a composite edit list (rejected: larger change to every sink).
- Decision: ownership by onset for the replace span. Rationale: matches section editing (MG-437) and keeps notes that
  ring into the span intact. Alternative: cut overlapping notes (rejected: changes notes outside the pasted bars).
- Decision: insert shifts only the target tracks' notes. Rationale: a part-level paste; moving tempo, meter or sections
  is section editing's job. Alternative: shift the whole song (rejected: surprising, touches tracks not pasted into).
- Decision: span length from the song's bar positions (barToTick(bar + n) - barToTick(bar)). Rationale: correct under
  meter changes.
