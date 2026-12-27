# Contract: tempo words, corrections and refusals of a new request (reading 3)

1. Spoken tempo: a ones word (one..nine), then a space or a hyphen, then a number in words from ten to ninety-nine ("forty",
   "seventy-four"), directly before a tempo unit, is ones x 100 + that number ("one forty BPM" = 140). Every other number-word form keeps
   its earlier value ("forty BPM" = 40, "one hundred forty bpm" = 140).
2. Correction: after a stated tempo, words of correction (no; the stronger make that, make it, or rather, rather, i mean, actually,
   sorry, wait; in any sequence), with commas, dashes, spaces or a sentence end around them, then a number of two or three digits.
   It replaces the tempo when it is 20..300 and either nothing but spaces and then punctuation (, . ; ! ? )) or the end of the text
   follows it, or a stronger word came before it and a tempo unit follows it. "no" alone before a tempo with more words after it
   refuses that tempo (it is no second tempo). A count of something (a number followed by a word, "/", "%" or ":") changes nothing,
   with no line; any other number not taken gives `"<phrase>" is not read as a new tempo, so the tempo stays <bpm>`. A tempo with
   "no" or "not" just before it is never the tempo: `"not 140 bpm" is refused, so it is not the tempo`. The correction line is
   `tempo 120 corrected to 126`. Several corrections: the last wins. A corrected tempo does not count as a second tempo. Spoken
   numbers: "a hundred and twenty bpm" is 120.
3. Refusal: an instrument word whose word before is without, no, minus or except (or whose word two before is one of them and the word
   between is a, an, the or any) is not stated, unless it also occurs elsewhere unrefused. Each refused word gives the conflict line
   `"without drums" is not understood: the text cannot leave a part out, so drums may still play` (the refusal word and the instrument word
   as written, lower-cased). Only blanks (one line break at most) or one hyphen may stand between these words: "no, drums up
   front" refuses nothing. An instrument name (MG-3321: choir, violin, cello, electric bass, sitar, ...) after a refusal is
   no request, so the plan does not add it, and gives the same line with the whole name; its words name no part ("without
   electric bass" does not ask for bass). A name that is also asked for without a refusal is a request, with no line. Known
   limit: only the name right after the refusal is refused ("without violin or cello" still asks for the cello).
4. The read-back's `notes` holds the lines of 2 and 3 in text order. A brief with the mark 3 shows the same lines (ai::requestNoteLines):
   warnings of `studio song create --brief`, `request_notes` of `midigenesis_ws compose --brief --json` and "note: <line>" in its
   text; with a tempo field, without the correction line.
5. A stored brief without the mark, or marked 2, reads none of 1-3; its note names each difference: `"forty bpm" is 40 BPM` (the words the earlier reading took),
   `"without drums" asks for drums`.
