# Feature Specification: MG-149 Parser and AST

**Feature Branch**: `worktree-agent-a4e5c2c396632e70f` (spec directory `149-mg-149-parser-and-ast`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-149 Parser and AST: Implement recursive descent or audited bounded parser for song, track, section, theme, harmony and engine statements. Acceptance: Roundtrip canonical AST; malformed/deep input refused. Builds on the MG-147 AST/contract and MG-148 lexer; error recovery with multiple diagnostics, depth limits."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals.

- Q: When may a keyword be used as a name? → A: Only where a name is mandatory (after SECTION, THEME, TRACK, FROM, FOLLOW TRACK, in SECTIONS lists, HARMONY inside a section block, TRACK-level THEME). Where a name is optional (`HARMONY [name] {`, `FOLLOW HARMONY [name]`) only a non-keyword identifier is taken as the name, so `FOLLOW HARMONY REGISTER D2..D3` stays unambiguous.
- Q: How does the parser recover? → A: Statement level: report, then skip tokens (tracking `{}`/`[]` balance iteratively, no recursion) to the next top-level statement keyword at depth 0 or end of input. Item level inside a block: skip to the next `;`, item keyword at the block's depth, or the closing `}`. One error per malformed statement/item; subsequent statements are still checked.
- Q: Where can enumerated words appear and how are they normalized? → A: `TYPE`, `ROLE`, `DEVELOPMENT` and the KEY mode accept identifiers in any case and are lowercased to the canonical enum form; development must be one of the MG-147 enumeration values.
- Q: How is the parsed document validated before being returned? → A: After parsing with no errors, the document's canonical JSON is passed through the MG-147 schema loader; any schema diagnostic is reported (code preserved, location of the owning statement) and no document is returned. This guarantees text and JSON share one validation rule set.
- Q: What resource limits apply to the parser itself? → A: Lexer limits (MG-148) plus at most 8 nested harmony repeat groups (canonical JSON for 8 groups stays within the MG-147 JSON depth cap of 32, so every accepted text document can be reloaded as JSON), and the shared 100-diagnostic cap across lexer and parser diagnostics. Recovery never recurses.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Readable text compiles to the canonical AST (Priority: P1)

A composer writes an MGL text plan (`MGL 1`, `COMPOSITION`, `TEMPO`, `KEY`, `METER`, `PICKUP`,
`PPQ`, `SECTION`, `HARMONY`, `THEME`, `TRACK ... { ENGINE ...; ... }`). The parser produces exactly
the same canonical AST as the equivalent JSON document, so text and JSON are interchangeable.

**Why this priority**: The MGL contract states that the readable syntax compiles to the same AST; this is the acceptance "roundtrip canonical AST".

**Independent Test**: For each text fixture with a JSON twin, parse the text, dump the canonical JSON and compare byte-for-byte with the JSON fixture; reload that JSON and confirm the AST is identical.

**Acceptance Scenarios**:

1. **Given** the reference plan text, **When** parsed, **Then** its canonical JSON equals `valid/reference_plan.json`.
2. **Given** a text plan using every statement and item form (positions, pickups, tuplets, repeat groups, follow targets, params, section scopes), **When** parsed, **Then** its canonical JSON equals the matching JSON fixture.
3. **Given** any parsed document, **When** dumped to JSON and loaded back, **Then** the AST is identical (roundtrip).

---

### User Story 2 - Several mistakes reported in one pass (Priority: P1)

A composer's plan contains several independent mistakes (unknown statement word, missing number,
bad pitch, duplicate `COMPOSITION`, unclosed brace). The parser reports each with code, line,
column and hint, recovers at the next statement or item, and returns no document.

**Why this priority**: Error recovery with multiple diagnostics is required.

**Independent Test**: A malformed-case manifest lists inputs and expected `code@line:col` sequences.

**Acceptance Scenarios**:

1. **Given** a plan with 4 independent statement errors, **When** parsed, **Then** 4 diagnostics are reported in source order and no document is returned.
2. **Given** a lowercase keyword such as `track`, **Then** the diagnostic hint says keywords are uppercase.
3. **Given** a document missing the `MGL 1` header, or with `MGL 2`, **Then** it is refused with a version diagnostic.

---

### User Story 3 - Deep, huge or hostile input is refused safely (Priority: P1)

Text from an untrusted source may be deeply nested, huge, or garbage. The parser refuses it with
typed diagnostics, bounded time and without unbounded recursion.

**Why this priority**: Acceptance requires malformed/deep input to be refused.

**Independent Test**: Harmony groups nested beyond the depth limit, thousands of unmatched braces,
oversized input and thousands of random mutations are refused without crash within time bounds.

**Acceptance Scenarios**:

1. **Given** harmony groups nested 40 deep (limit 8), **Then** `mgl.parse.too_deep` is reported once and parsing continues after the group.
2. **Given** 100000 `{` characters, **Then** the parser terminates quickly with bounded diagnostics.
3. **Given** input over the size cap, **Then** the lexer's `mgl.lex.too_large` is returned and no document.

### Edge Cases

- Keywords used as names (`SECTION THEME 32 BARS`) are accepted where a name is mandatory.
- `HARMONY { ... }` without a name gets the default name `main`; `FOLLOW HARMONY` without a name targets `main`.
- Optional `;` separators anywhere between statements and items; none required.
- `TEMPO 128 BPM` and `TEMPO 128` are equivalent; `16 BAR` and `16 BARS` are equivalent.
- `[ ... ]` without `xN` repeats once; `x0` or malformed counts are errors.
- Fractions in the wrong context (`METER 4/4.`, `PICKUP 1/3`, `BEAT 1/4t`) are errors with hints.
- Duplicate singleton statements (`COMPOSITION`, `KEY`, `PICKUP`, `PPQ`) and duplicate single items in a block (`ENGINE` twice) are errors.
- Lexical errors are reported together with parse errors; any error means no document.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The parser MUST accept MGL text and produce either a document (no errors) or diagnostics (one or more errors).
- **FR-002**: The text MUST start with `MGL <version>`; only version 1 is accepted.
- **FR-003**: The parser MUST support the statements and items in the MG-147 contract §3 text column: COMPOSITION, PPQ, PICKUP, TEMPO (BPM, AT BAR n [BEAT b]), KEY TONIC_MODE, METER n/d [AT BAR n], SECTION name n BARS [{ TYPE, ENERGY, TENSION, HARMONY }], HARMONY [name] { bars with `|`, multi-chord bars, `[ ... ] xN` groups }, THEME name [FROM name] { MOTIF, RHYTHM, DEVELOPMENT }, TRACK name { ENGINE, ROLE, FOLLOW HARMONY [name] | FOLLOW TRACK name, REGISTER p..p, THEME, VARIATION, PARAM k = v, SECTIONS a, b, CHANNEL, PROGRAM }.
- **FR-004**: Parsed documents MUST equal the JSON-loaded documents for the same plan (canonical JSON byte-identical), and MUST pass the MG-147 schema loader.
- **FR-005**: Value notations (identifiers, pitches, chords, durations, beats, enumerations) MUST be validated with the MG-147 rules and reported at the token location.
- **FR-006**: The parser MUST recover from errors at statement and item boundaries and report multiple diagnostics (bounded at 100).
- **FR-007**: Nesting MUST be bounded (default: 8 nested repeat groups) without unbounded recursion, including during error recovery.
- **FR-008**: Diagnostics MUST use stable `mgl.parse.*` codes with line, column and hint.
- **FR-009**: A convenience entry point MUST accept either JSON or text (JSON when the first significant character is `{`).
- **FR-010**: The parser MUST live in the Qt-free core and be exercised by the core-only check.

### Key Entities

- **Parse result**: optional document + diagnostics.
- **Parse limits**: lexer limits + maximum nesting depth + diagnostic cap.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of text fixtures with JSON twins (at least 2, covering every statement and item form) roundtrip byte-identically.
- **SC-002**: 100% of malformed-case manifest entries report the expected codes at expected positions.
- **SC-003**: Deep (40 levels), brace-bomb (100000 braces) and oversized inputs are refused in under 1 second each.
- **SC-004**: 3000 seeded random mutations of text fixtures parse without crash; a document is returned if and only if there are no error diagnostics.
- **SC-005**: Historical tests remain green in Debug, Release and core-only builds.

## Assumptions

- Semantic checks (name resolution, registered engines, ranges, cycles) are MG-150; the parser accepts e.g. `ENGINE unknown_engine`.
- Canonical text formatting (AST → text) is MG-156; roundtrip here is text → AST → JSON → AST.
- Source locations are attached to AST nodes for later diagnostics but are not part of canonical JSON.
