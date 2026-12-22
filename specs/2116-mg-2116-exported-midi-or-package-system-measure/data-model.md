# Data Model: MG-2116

- ComposeRequest.velocityArc: string; "" (absent) or "phrase" = today; "section" = per-section arc. Any other value in stored
  JSON is read as "" (old route). JSON key `velocityArc`, written only when "section".
- HumanizeOptions.sectionSpans: vector of ArcSpan {start, firstBarEnd, end} ticks, sorted, non-overlapping, start < firstBarEnd <= end;
  empty = phrase arc. Overlapping sections: the first span containing the note's start wins.
