# Feature Specification: MG-148 Lexical grammar

**Feature Branch**: `worktree-agent-a4e5c2c396632e70f` (spec directory `148-mg-148-lexical-grammar`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-148 Lexical grammar: Specify tokens, identifiers, quoted strings, comments, units, rational durations and error locations. Acceptance: Golden lexical cases, malformed input and resource caps. Builds on the MG-147 contract: UTF-8 input, 1-based line/column, bounded input size and token count, actionable diagnostics, Qt-free core."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: What does the lexer do with invalid UTF-8? → A: It reports every invalid sequence (bounded by the diagnostic cap) as `mgl.lex.invalid_utf8` with its location and produces no tokens other than end-of-input; partially decoding untrusted bytes is not attempted.
- Q: Does an erroneous lexeme produce a token? → A: No. Malformed strings, numbers, overlong words and stray characters produce a diagnostic only; the token stream contains only well-formed tokens so the parser never sees garbage, and source locations of later tokens stay exact.
- Q: How are golden lexical cases stored? → A: `tests/fixtures/mgl/lex/<name>.mgl` input with `<name>.tokens` expected dump (one token per line: `line:col Kind text`, strings JSON-escaped); a malformed-case manifest `lex/errors.json` maps input text to expected `code@line:col` lists.
- Q: Which keyword set is reserved? → A: `AT BAR BARS BEAT BPM CHANNEL COMPOSITION DEVELOPMENT ENERGY ENGINE FOLLOW FROM HARMONY KEY METER MGL MOTIF PARAM PICKUP PPQ PROGRAM REGISTER RHYTHM ROLE SECTION SECTIONS TEMPO TENSION THEME TRACK TYPE VARIATION`; additions are backward compatible only if the parser still accepts the word as a name where names are expected (MG-149 accepts keywords in name positions).
- Q: How is random-input robustness demonstrated without new dependencies? → A: A deterministic in-test generator (the project's seeded RNG) produces 5000 random and mutated inputs from the golden files; the test asserts termination, end-of-input token, and diagnostic bound.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Tokenize readable MGL text exactly (Priority: P1)

A composer writes an MGL text plan (for example the reference plan from the MG-147 contract). The
lexer turns it into a deterministic token stream — keywords, names, pitch/chord symbols, numbers,
fractions/durations, strings and punctuation — each with its line and column, which the parser
(MG-149) consumes.

**Why this priority**: Every later text-syntax feature depends on a stable, exact token stream.

**Independent Test**: Lex each golden input and compare its token dump byte-for-byte with the
checked-in golden expectation.

**Acceptance Scenarios**:

1. **Given** the reference plan text, **When** lexed, **Then** the token dump equals the golden file and there are no diagnostics.
2. **Given** inputs exercising every token kind (keywords, identifiers, symbols such as `F#4`, `C/E`, `Bb-1`, integers, decimals, fractions with dots and tuplets, strings with escapes, ranges `D2..D3`, punctuation, comments), **When** lexed, **Then** each golden dump matches.
3. **Given** the same input lexed twice, **Then** the outputs are identical.

---

### User Story 2 - Actionable errors at exact locations (Priority: P1)

A composer makes a typo (unterminated string, stray `$`, unclosed comment, `12abc`). The lexer
reports every problem with a stable code, line, column and a hint, keeps going where it safely
can, and never crashes.

**Why this priority**: Diagnostics with locations are a roadmap requirement for MGL.

**Independent Test**: Malformed inputs produce the expected codes at expected line:column positions;
several independent errors in one input produce several diagnostics.

**Acceptance Scenarios**:

1. **Given** an input with an unterminated string on line 3, **When** lexed, **Then** `mgl.lex.unterminated_string` is reported at the string's opening quote position and lexing continues on the next line.
2. **Given** an input containing `$`, a backslash or a backtick outside strings, **Then** `mgl.lex.unexpected_char` is reported with a hint that MGL has no expressions, paths or shell syntax.
3. **Given** four independent lexical errors, **Then** four diagnostics are reported in source order.

---

### User Story 3 - Hostile and oversized input is refused within bounds (Priority: P1)

Text may come from an untrusted provider. Oversized input, too many tokens, overlong words or
strings, invalid UTF-8 and binary noise are refused with typed diagnostics and bounded work.

**Why this priority**: Acceptance explicitly requires resource caps and malformed-input handling.

**Independent Test**: Cap-exceeding inputs and random byte noise produce the documented codes, never
crash, and finish quickly.

**Acceptance Scenarios**:

1. **Given** input larger than the size cap, **Then** `mgl.lex.too_large` and no tokens.
2. **Given** more tokens than the token cap, **Then** `mgl.lex.too_many_tokens` and lexing stops.
3. **Given** invalid UTF-8, **Then** `mgl.lex.invalid_utf8` at the offending position.
4. **Given** thousands of random byte strings, **Then** every run ends with a terminating end-of-input token and a bounded number of diagnostics.

### Edge Cases

- Empty input and comment-only input (only end-of-input token).
- Byte-order mark at the start (ignored, columns unaffected); CRLF, lone CR and LF line endings.
- Tabs count as one column; columns count Unicode code points, not bytes.
- Non-ASCII outside strings/comments (refused) vs inside strings/comments (allowed).
- `1/4..` (dotted twice) vs `1/4..1/2` (fraction, range, fraction); `1..5` (range of integers).
- Negative numbers (`-3`) vs negative fractions (refused).
- Keywords are uppercase only; `track` is an identifier, `TRACK` a keyword.
- Unterminated block comment; nested `/*` inside a block comment is plain text.
- Numbers with more than 18 digits; words longer than 64 characters; strings longer than 4096 bytes.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The lexer MUST accept UTF-8 text and produce an ordered token list terminated by exactly one end-of-input token, plus a diagnostic list.
- **FR-002**: Every token and diagnostic MUST carry a 1-based line and column (code-point columns) and a byte offset.
- **FR-003**: The lexer MUST recognize the token kinds: keyword, identifier, symbol (pitch/chord words containing `#`, `+`, `(`, `)`, slash-bass or negative octave), integer, decimal, fraction (N/D with optional dots and tuplet suffix), string, and punctuation `{ } [ ] ; , | = ..`.
- **FR-004**: Keywords MUST be a fixed, documented uppercase set covering the MG-147 text forms, including the unit words `BPM`, `BAR`, `BARS`, `BEAT`.
- **FR-005**: Identifiers MUST follow the MG-147 identifier alphabet; keywords are case-sensitive.
- **FR-006**: Quoted strings MUST support the escapes `\n \t \r \" \\ \u{X..XXXXXX}`, MUST NOT span lines, and MUST reject control characters and invalid escapes.
- **FR-007**: Comments MUST be `//` to end of line and non-nesting `/* ... */`.
- **FR-008**: Fractions MUST be lexed as one token keeping their raw spelling (so `6/8` is not reduced); their musical validity (duration, meter, beat) is checked by the parser per context.
- **FR-009**: The lexer MUST report each lexical error with a stable code, message, location and hint, recover, and continue where safe, bounded by the diagnostic cap.
- **FR-010**: The lexer MUST enforce caps: input 1 MiB, 200000 tokens, words 64 characters, strings 4096 bytes, numbers 18 digits, 100 diagnostics.
- **FR-011**: Characters that could express paths, shell commands or expressions (`$`, `` ` ``, `\`, `&`, `<`, `>`, `!`, `/` outside fractions/slash chords/comments) MUST be lexical errors.
- **FR-012**: A deterministic textual token dump MUST exist for golden tests.
- **FR-013**: The lexer MUST be part of the Qt-free core and covered by the core-only check.

### Key Entities

- **Token**: kind, spelling/decoded value, location, integer/decimal value.
- **Lexical limits**: the caps in FR-010.
- **Lex result**: tokens + diagnostics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of golden lexical cases (at least 6 files covering every token kind) match byte-for-byte.
- **SC-002**: 100% of malformed-input cases report the expected code at the expected line:column.
- **SC-003**: A 1 MiB valid input lexes in under 1 second; cap-exceeding inputs are refused in under 1 second.
- **SC-004**: 5000 random/mutated inputs lex without crash, each ending with end-of-input and at most 101 diagnostics.
- **SC-005**: All historical tests remain green in Debug, Release and core-only configurations.

## Assumptions

- The token stream (not the lexer) decides grammar validity; e.g. `METER 1/4t` is a parser error.
- `R` (rest) and `x2` (repeat count) are ordinary identifiers interpreted by the parser.
- Line numbering resets nothing across BOM; a BOM is only recognized at byte 0.
- Diagnostics use the MG-147 diagnostic model.
