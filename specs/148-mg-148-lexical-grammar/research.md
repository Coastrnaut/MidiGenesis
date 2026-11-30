# Research: MG-148 Lexical grammar

## R-148-1 Lexer technique
- **Decision**: hand-written scanner with ≤ 3-character lookahead.
- **Rationale**: no generator dependency (license/toolchain), exact control of locations, caps and recovery.
- **Alternatives**: regex-based (rejected: backtracking risk, poor diagnostics); flex/re2c (rejected: new build dependency).

## R-148-2 Fractions are context-free tokens
- **Decision**: `N/D` with optional dots/tuplet is one `Fraction` token with raw spelling.
- **Rationale**: `4/4` (meter), `5/2` (beat) and `1/8t` (duration) share a shape; reduction would lose `6/8` vs `3/4`.
- **Alternatives**: separate Integer `/` Integer tokens (rejected: whitespace `1 / 4` would become valid and ambiguous with slash chords).

## R-148-3 Chord and pitch words
- **Decision**: `Symbol` token kind for words containing `# + ( )`, `/A-G` or `-digit`.
- **Rationale**: chord symbols (`C7(#11)`, `C/E`) and pitches (`F#4`, `Bb-1`) must be single tokens; none of these characters has another grammatical role, so this is unambiguous.

## R-148-4 Columns
- **Decision**: code-point columns, tab = 1, BOM ignored.
- **Rationale**: matches editor behaviour for UTF-8 in most tools; predictable for golden tests.

## R-148-5 Robustness evidence
- **Decision**: seeded `mg::RandomStream` generator of random bytes and mutations of golden inputs (5000 cases).
- **Rationale**: deterministic, no new dependency; full fuzzing campaign is MG-166.

Sources: MG-147 contract; autocreator.md §2 (diagnostics with source location, no executable constructs).
