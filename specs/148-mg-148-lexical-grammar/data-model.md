# Data model: MG-148

| Entity | Fields | Rules |
|---|---|---|
| `TokenKind` | Keyword, Identifier, Symbol, Integer, Decimal, Fraction, String, LBrace, RBrace, LBracket, RBracket, Semicolon, Comma, Pipe, Equals, DotDot, EndOfInput | |
| `Token` | `kind`, `text` (spelling; decoded value for String), `loc` (`SourceLocation`), `intValue` (Integer), `number` (Integer/Decimal) | only well-formed lexemes become tokens |
| `LexLimits` | `maxBytes`=1 MiB, `maxTokens`=200000, `maxStringBytes`=4096, `maxWordLength`=64, `maxDiagnostics`=100 | numbers max 18 digits (fixed) |
| `LexResult` | `tokens` (ends with one EndOfInput), `diagnostics` | `ok()` = no error diagnostics |
