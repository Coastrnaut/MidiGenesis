# Contract: the length of a plan made from a brief

1. A brief with a duration field: unchanged (the field wins).
2. Otherwise, with reading 3: the first stated length of the text. Seconds or minutes: the plan's target length; the translation row
   `length | <s> s | <plan s> s | kept|changed` (as for the field). Bars: the sections scaled to <n> bars; the row
   `length | <n> bars | <plan bars> bars | kept|changed`, kept within one bar per plan section.
3. "N bars" followed by "of", "each", "per" or a part of a song is no song length (spec Clarifications).
4. With reading 1 or 2, or without a stated length: today's draft; the section rows say `default`.
5. A brief without a reading field whose text states a length: `reading_note` names `its plan keeps the default length, not "<phrase>"`.
6. markNewBrief marks a brief with reading 3 when its text states a length.
