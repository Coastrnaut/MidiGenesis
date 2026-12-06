# Data model (MG-881)

- Document::spans: map JSON pointer -> SourceLocation (line, column, offset) of the token that holds the value of that plan
  part; text input only; empty for JSON input and documents built in code; not serialized; ignored by sameAst.
- Document::nameSpans: map JSON pointer of a map entry (for example `/tracks/0/params/span`) -> location of its key token.
- Diagnostic: unchanged fields; only `location` is replaced for text input.
- Locator baseline (tests/r6/mgl/diagnostics/locator-baseline.json): per code and per stage the census hits Q1..Q4 before
  the change; the locator test requires the current hits to be at least these.
