# Contract: tempo words, corrections and refusals of a new request (reading 3)

1. Spoken tempo: a ones word (one..nine), then a space or a hyphen, then a number in words from ten to ninety-nine ("forty",
   "seventy-four"), directly before a tempo unit, is ones x 100 + that number ("one forty BPM" = 140). Every other number-word form keeps
   its earlier value ("forty BPM" = 40, "one hundred forty bpm" = 140).
2. Correction: after a stated tempo, commas and spaces, a correction word (no, sorry, actually, i mean, make that, or rather, rather),
   commas and spaces, then a number of two or three digits from 20 to 300 replaces that tempo, but only when a tempo unit follows it
   or nothing but spaces and then punctuation (, . ; ! ? )) or the end of the text ("no, 126", "actually 172.", "no 126 bpm"). Any
   other number keeps the first tempo ("no 808 drums", "no 16 bar intro", "make that 32 bars", "I mean 350"): in doubt the first
   tempo stays, with no line. The conflict line is `tempo 120 corrected to 126`. Several corrections: the last wins. The corrected
   tempo does not count as a second tempo.
3. Refusal: an instrument word whose word before is without, no, minus or except (or whose word two before is one of them and the word
   between is a, an, the or any) is not stated, unless it also occurs elsewhere unrefused. Each refused word gives the conflict line
   `"without drums" is not understood: the text cannot leave a part out, so drums may still play` (the refusal word and the instrument word
   as written, lower-cased).
4. The read-back's `notes` holds the lines of 2 and 3 in text order. A brief with the mark 3 shows the same lines (ai::requestNoteLines):
   warnings of `studio song create --brief`, `request_notes` of `midigenesis_ws compose --brief --json` and "note: <line>" in its
   text; with a tempo field, without the correction line.
5. A stored brief without the mark, or marked 2, reads none of 1-3; its note names each difference: `"forty bpm" is 40 BPM` (the words the earlier reading took),
   `"without drums" asks for drums`.
