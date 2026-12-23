# Contract: the length of a plan made from a brief

1. A brief with a duration field: unchanged (the field wins).
2. Otherwise, with reading 3: the one length of the text for the whole song (item 3). Seconds or minutes: the plan's target length;
   the translation row `length | <s> s | <plan s> s | kept|changed` (as for the field). Bars: the sections scaled to <n> bars; the row
   `length | <n> bars | <plan bars> bars | kept|changed`, kept within one bar per plan section.
3. Every length and time of the text is read first (composer::lengthMentions), never from an article or an ordinal, then given
   to the whole song, a part, a repeat or form, or unclear, by the rules of the spec's Clarifications: the song only with a
   positive sign (a song word it describes, a request or a verb about the whole next to it, or standing alone in its phrase).
   Exactly one length for the whole song counts; none, or several that differ, give no length.
7. In doubt the default length is said: `note: the plan keeps the default length, as the text gives no length for the whole song:
   "<phrase>" (<owner>)[, ...]; write one length for the whole song, such as "32 bars long" or "3 minutes", to set it` ("several
   lengths for the whole song that differ" for several); a length under 10 seconds gets `note: the plan follows "<phrase>", a song
   of only <n> second(s); ...`. It is a warning of `studio song create --brief` (beside the stored brief's `reading_note` text of
   item 5), `length_note` of `midigenesis_ws compose` and a "Note:" line in the studio window's brief.
8. `midigenesis_ws compose --brief` with reading 3 makes the length of item 2 (bars at the plan's tempo and metre), not the prompt
   compiler's time.
4. With reading 1 or 2, or without a stated length: today's draft; the section rows say `default`.
5. A brief without a reading field whose text states a length: `reading_note` names `its plan keeps the default length, not "<phrase>"`.
6. markNewBrief marks a brief with reading 3 when its text states a length, also while its length field is set (the field still wins).
