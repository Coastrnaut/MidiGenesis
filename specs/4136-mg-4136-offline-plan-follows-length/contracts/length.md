# Contract: the length of a plan made from a brief

1. A brief with a duration field: unchanged (the field wins).
2. Otherwise, with reading 3: the first stated length of the text. Seconds or minutes: the plan's target length; the translation row
   `length | <s> s | <plan s> s | kept|changed` (as for the field). Bars: the sections scaled to <n> bars; the row
   `length | <n> bars | <plan bars> bars | kept|changed`, kept within one bar per plan section.
3. Bars are a song length only in the forms of the spec's Clarifications ("N bars long", "in total", "overall", "a N-bar song",
   "length N bars", "running N bars", "a song of N bars", bars as a whole phrase); a form name, "every N bars", "after N bars" and a
   part of a song are no length.
7. In doubt the default length is said: `note: "<phrase>"[, "<phrase>"] is|are not read as the song's length, so the plan keeps the
   default length; write "32 bars long" or a time such as "3 minutes" to set it`, a warning of `studio song create --brief` (beside the
   stored brief's `reading_note` text of item 5) and `length_note` of `midigenesis_ws compose`.
4. With reading 1 or 2, or without a stated length: today's draft; the section rows say `default`.
5. A brief without a reading field whose text states a length: `reading_note` names `its plan keeps the default length, not "<phrase>"`.
6. markNewBrief marks a brief with reading 3 when its text states a length, also while its length field is set (the field still wins).
