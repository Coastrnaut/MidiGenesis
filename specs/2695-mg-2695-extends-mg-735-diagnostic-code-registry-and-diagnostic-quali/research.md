# Research: MG-2695

## R1: Where the census Q3 misses come from (probe `mg_core_tests r6_mgl_diag_quality <root> --probe CODE`)

- unknown_scale: the parser lowercases the mode, the message quotes `nosuchmode`, the seed span is `D_NOSUCHMODE`.
- cadence_mismatch: the goal is stored lowercase (`authentic`); the span is `AUTHENTIC`.
- bad_enum: `word()` lowercases; only the lowercase `narrow` seeds matched (6/25).
- lex non_ascii, invalid_escape, unterminated_string, word_too_long: the message quotes nothing.
- jsonschema const, enum, pattern: the message names the rule but not the value.
- ppq_indivisible: names the beat `1/8`, not the meter `3/8`.
- tx.schema.version: names the expected version, not the given one.
- too_many_tracks: names the first track without a channel (`M15`) only; the seeded later track (`X1`) is unnamed.

## R2: Decisions

- Decision: quote the text form spelling. For KEY and MODULATE the message ends `in KEY <TONIC>_<MODE>` /
  `in MODULATE <TONIC>_<MODE>` with the mode upper-cased as `mgl format` writes it; SCALE ends `in SCALE <NAME>`.
  The first quote keeps the stored scale, so the fix-it parse (`quoted(message, 0)`) and its fixes stay the same.
  Rationale: the semantic stage sees the document, not the source text; the formatted spelling is how the plan reads.
  Alternatives: a raw-token field in the AST (changes a public struct used in aggregate initialisers; rejected).
- Decision: cadence_mismatch adds `(CADENCE <TYPE>)` after the quoted goal, same reason.
- Decision: bad_enum quotes the token as written (the parser has it). The fix-it compares case-insensitively through
  `nearestName`; any new fix it finds is named in the report.
- Decision: lexer messages quote source text: escape from the backslash to the closing `}` (when on the line within 8
  characters), the character plus `U+XXXX`, the unterminated string up to 64 bytes (cut on a code-point boundary,
  `...` when cut), the long word up to 256 bytes.
- Decision: jsonschema messages quote the JSON value (`dump()`, capped at 64 bytes with `...`).
- Decision: ppq_indivisible starts `METER n/d:`; tx.schema.version appends `; got <value>` (the JSON text of the
  member, or `missing`).
- Decision: too_many_tracks keeps one diagnostic at the first track without a channel and names all such tracks, up to
  8, then `and N more`.
- Census seeds are not changed (clarification 1).
