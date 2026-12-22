# Data Model: MG-2116

- ComposeRequest.velocityArc: string; "" (absent) or "phrase" = today; "section" = per-section arc. Any other value in stored
  JSON is read as "" (old route). JSON key `velocityArc`, written only when "section".
- HumanizeOptions.sectionSpans: vector of (start tick, end tick), sorted, non-overlapping; empty = phrase arc. First-bar end is
  derived per span by the caller and passed alongside (span triple: start, first-bar end, end).
