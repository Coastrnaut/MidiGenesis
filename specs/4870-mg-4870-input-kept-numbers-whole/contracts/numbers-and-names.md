# Contract: numbers and names on the command line

1. An output that is, or may be, a file that the command reads is refused before the first write. Exit codes stay: 5 for `mgl registers`,
   the usage code elsewhere (studio: `studio.usage.output_is_input`; `lanes`: 3 as for its other output refusals), 7 for a place in a
   song's own folder. When the system cannot tell, the text says that and names a way out.
2. The options of the spec's table: the whole text or a refusal with the usage code (2), before anything is written. Studio commands keep
   `studio.validation.lock` (5) for a list of ids: that is the usage code of `studio lock` for its selectors (FR-006).
3. Whole number: digits, blanks and line ends around them, a plus sign and `.0` after them allowed, inside the range; `--max-jobs` also takes -1. Number: digits, one point, an
   exponent, a sign, or `0x78`; blanks and line ends around it allowed; finite, and 0 or more for hours and seconds (`must be a number from 0, with a point before decimals`).
4. The sentence is `--NAME must be a whole number from A to B (got 'TEXT')` or `--NAME must be a number, with a point before decimals (got
   'TEXT')`. A range rule that a command had before keeps its own sentence and adds the text as typed.
