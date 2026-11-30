# MGL lexical grammar, version 1

Input: UTF-8 bytes (optional BOM at byte 0), at most 1 MiB. Output: tokens + diagnostics.

```text
trivia      := ws | line_comment | block_comment
ws          := ' ' | '\t' | '\n' | '\r'
line_comment:= '//' { any except '\n' '\r' }
block_comment := '/*' { any } '*/'                     (non-nesting)
word        := [A-Za-z_] { [A-Za-z0-9_] | sym }       (<= 64 chars)
sym         := '#' | '+' | '(' | ')' | '/' [A-G] (lookahead) | '-' [0-9] (lookahead)
keyword     := word without sym, in KEYWORDS          (case-sensitive)
identifier  := word without sym, not a keyword
symbol      := word containing at least one sym        (pitches F#4 Bb-1, chords C/E G7(#11))
integer     := ['-'] digit{1..18}
decimal     := ['-'] digit+ '.' digit+
fraction    := digit+ '/' digit+ [dots] [tuplet]        (no sign)
dots        := '.' | '..' | ...                         (only when the dot run is not followed by a digit)
tuplet      := 't' [ digit+ [ ':' digit+ ] ]
string      := '"' { char | escape } '"'               (single line, decoded <= 4096 bytes)
escape      := '\n' | '\t' | '\r' | '\"' | '\\' | '\u{' hex{1..6} '}'   (scalar value, not 0)
punct       := '{' '}' '[' ']' ';' ',' '|' '=' '..'
```

A number immediately followed by a letter, digit, `:` or (after a fraction) `/` is
`mgl.lex.malformed_number`. Any other character is `mgl.lex.unexpected_char`
(non-ASCII outside strings/comments: `mgl.lex.non_ascii`).

KEYWORDS: `AT BAR BARS BEAT BPM CHANNEL COMPOSITION DEVELOPMENT ENERGY ENGINE FOLLOW FROM HARMONY KEY
METER MGL MOTIF PARAM PICKUP PPQ PROGRAM REGISTER RHYTHM ROLE SECTION SECTIONS TEMPO TENSION THEME
TRACK TYPE VARIATION` (units: `BPM BAR BARS BEAT`).

Locations: line 1-based (LF, CRLF or lone CR end a line); column 1-based in code points; tab = 1.

Diagnostic codes: `mgl.lex.too_large`, `mgl.lex.invalid_utf8`, `mgl.lex.non_ascii`,
`mgl.lex.unexpected_char`, `mgl.lex.unterminated_string`, `mgl.lex.invalid_escape`,
`mgl.lex.control_char`, `mgl.lex.string_too_long`, `mgl.lex.unterminated_comment`,
`mgl.lex.malformed_number`, `mgl.lex.number_too_long`, `mgl.lex.word_too_long`,
`mgl.lex.too_many_tokens`, `mgl.too_many_diagnostics`.

Golden dump: one line per token `line:col Kind text` (String text JSON-escaped; EndOfInput has no text).

API (`include/midigenesis/mgl/lexer.h`): `LexResult lex(std::string_view, const LexLimits& = {})`,
`dumpTokens`, `tokenKindName`, `isKeyword`, `keywords`.
