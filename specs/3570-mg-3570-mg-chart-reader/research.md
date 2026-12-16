# Research: MG Chart reader

## R1 Which builder version is the reference?
- Decision: the current copies (industrial song-tools `build_song.py`, 2026-12-13 02:34; funk `tools/build_song.py` with DECISIONS 12 and 14).
- Rationale: on 2026-12-13 23:58 EST the current Python builders rebuilt all 400 delivered MIDIs from their delivered
  `source.txt` byte for byte (200 industrial, 200 funk; scratch check, no AI call). Older versions (four industrial
  commits in the results repository) are not needed for parity.
- Alternatives: versioned reading profiles per builder commit; kept as a later option if a corpus change needs it.

## R2 How exact must text handling be?
- Decision: Python-equal. Decode UTF-8 with U+FFFD replacement; split lines like `str.splitlines` (\n, \r, \r\n, \v,
  \f, \x1c-\x1e, \x85, U+2028, U+2029); `split()`/`strip()` use Unicode whitespace; `#` comments and `//`/`;` tails
  are cut by the builder's rule `(^|\s)(//|;|#\s).*$`.
- Rationale: one different split changes a pattern and the whole song hash.
- Alternatives: ASCII-only handling; rejected because replies contain non-ASCII punctuation in comments and titles.

## R3 Numbers
- Decision: `number()` accepts `-?\d+(\.\d+)?(/\d+)?` (ASCII digits) and divides two correctly rounded doubles
  (`std::from_chars`); `int()` follows Python literal rules (surrounding whitespace, sign, underscores between digits).
  Exception texts follow CPython ("invalid literal for int() with base 10: '...'", "float division by zero",
  "list index out of range") so "cannot read this line (...)" diagnostics match.
- Alternatives: `std::stoi`/`atof`; rejected (accept trailing junk, locale).

## R4 Stable IDs
- Decision: pattern ID = its name (unique by the builder's rule); event ID = `<pattern>#<n>` (n from 1 in the
  pattern's final event order); occurrence ID = `s<section>.l<line ordinal in section>.p<position on the line>`.
- Rationale: depends only on the text; survives inserted comments (line numbers are kept separately).

## R5 Dialect differences (from the two builders, line by line)
| Item | industrial | funk |
|---|---|---|
| lanes | 26 + KIT + ANVIL | 27 + KIT |
| drum lanes | KICK SNARE HATS CYM TOMS MACH | KICK SNARE HATS CYM TOMS CONGA PERC |
| header words | no SWING | SWING (header and section) |
| PAT options | metre unit vel len | + swing late |
| PART | mapped to lanes | refused |
| drum letters | X x o g (120 94 72 40) | X O x o g h (120 106 94 72 40 26) |
| note letters | X O x o g | + h (28), g 44 instead of 46 |
| N with [..] | no | yes |
| mark after M length | no | yes |
| OLD part codes | 20 codes | none |
