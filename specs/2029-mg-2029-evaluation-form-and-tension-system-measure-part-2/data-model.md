# Data model: MG-2029

`FormUnit`: startBar (0-based), bars, letter (string "A".."Z", then "A2".. after 26), repeats (index of the earlier unit
or -1), transpose (semitones, 0 when new), similarity (0..1, 0 when new), onsets (count of pitched onsets).

`FormReading`: units (vector of FormUnit), form (letters joined without separators when all are single letters,
otherwise by spaces), basis ("sections" or "blocks4").

Rules: letters in order of first appearance; a unit with fewer than 4 onsets has repeats = -1 and is never the target
of a repeat; units of different tick length are never compared.
