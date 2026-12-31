# Contract: numbers and names on the command line

1. An output that is, or may be, a file that the command reads is refused before the first write. Exit codes stay: 5 for `mgl registers`,
   the usage code elsewhere, 7 for a place in a song's own folder.
2. The options of the spec's table: the whole text or a refusal with the usage code (2), before anything is written. Studio commands keep
   `studio.validation.lock`.
3. Whole number: digits only, inside the range. Number: digits, one point, an exponent, a sign; finite, and 0 or more for hours and seconds (`must be a number from 0, with a point before decimals`).
4. The sentence is `--NAME must be a whole number from A to B (got 'TEXT')` or `--NAME must be a number, with a point before decimals (got
   'TEXT')`. A range rule that a command had before keeps its own sentence.
