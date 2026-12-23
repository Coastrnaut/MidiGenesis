# Contract: new message text (codes, hints and locators unchanged)

| code | message (example) |
|---|---|
| mgl.sem.unknown_scale | `unknown scale 'nosuchmode' in KEY D_NOSUCHMODE` (also `in MODULATE A_X`, `in SCALE X`) |
| mgl.harm.cadence_mismatch | `cadence goal 'authentic' (CADENCE AUTHENTIC) at harmony bar 4 but iv -> i is a plagal cadence` |
| mgl.parse.bad_enum | `unknown voicing 'WIDE'` |
| mgl.lex.invalid_escape | `invalid unicode escape '\u{0}'`, `unknown escape sequence '\q'` |
| mgl.lex.non_ascii | `non-ASCII character 'é' (U+00E9) outside a string or comment` |
| mgl.lex.unterminated_string | `string literal '"abc' is not closed on this line` |
| mgl.lex.word_too_long | `word 'AAAA...' is 65 characters; limit is 64` (quote capped at 256 bytes) |
| mgl.jsonschema.const | `value 2 must be 1` |
| mgl.jsonschema.enum | `value "wide" must be one of [...]` |
| mgl.jsonschema.pattern | `value "a b" does not match <pattern>` |
| mgl.time.ppq_indivisible | `METER 3/8: a 1/8 beat is not a whole number of ticks at PPQ 25` |
| mgl.tx.schema.version | `mgl_patch must be 1; got 2` |
| mgl.arr.too_many_tracks | `no free MIDI channel for tracks 'M15', 'X1' (melodic tracks without CHANNEL)` |

The unknown-scale fix-it reads the scale from the first quote of the message; that stays the stored scale.
