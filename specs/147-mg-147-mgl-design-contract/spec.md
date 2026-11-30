# Feature Specification: MG-147 MGL design contract

**Feature Branch**: `worktree-agent-a4e5c2c396632e70f` (spec directory `147-mg-147-mgl-design-contract`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-147 MGL design contract: Define versioned JSON AST as authoritative music intermediate representation and optional readable text syntax. Acceptance: Schema fixtures validate; no second competing canonical score model. MGL lives in the Qt-free composition core; the AST is a plan/intent representation that reuses the existing time, rational and key types and later compiles into the existing canonical composition; it never stores a second note/track score. JSON form carries a version, a strict closed schema and a deterministic canonical dump; text syntax compiles to the same AST. No executable expressions, file paths, shell or network constructs."

## Clarifications

### Session 2026-11-30

Autonomous run: answers are documented reversible defaults chosen under the owner's standing
instruction, not owner approvals.

- Q: How are duplicate keys inside a JSON object handled? → A: Refused. The existing core JSON parser already rejects duplicate keys (`json.duplicate_key`); MGL reports it as `mgl.schema.json_parse` with the parser's message.
- Q: What are the resource caps for loading an MGL JSON document? → A: 1 MiB input, depth 32, 100000 total JSON elements, 100 diagnostics (then a final `mgl.too_many_diagnostics`); names at most 64 ASCII characters, title at most 256 bytes.
- Q: What exactly is an identifier? → A: ASCII `[A-Za-z_][A-Za-z0-9_]*`, 1..64 characters; case-sensitive; no dots, slashes, colons, dollar signs or spaces, which excludes paths, URLs, shell and expression syntax by construction.
- Q: How do keyword-like enumerations (follow kind, development, key mode) appear canonically? → A: Lowercase strings in JSON; the text syntax accepts the uppercase keyword form and normalizes it.
- Q: How is "no second competing canonical score model" demonstrated? → A: By (1) compile-time `static_assert`s that MGL time/key fields are `mg::Rational`/`mg::KeySignature`-compatible core types, (2) a conformance test enumerating the AST JSON field set and asserting no `notes`/`controls`/`events` collections, and (3) the contract document naming `mg::Composition` as the sole score of record and compilation target (MG-157).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Exchange a composition plan as versioned JSON (Priority: P1)

A composer, a CLI script or (later) a language-model planner writes a composition plan (title,
tempo, key, meter, sections, harmony, themes, tracks with engines) as one versioned JSON document.
MidiGenesis accepts the document only when it conforms to the closed MGL schema, and reports every
violation with the JSON path and an actionable message.

**Why this priority**: The JSON AST is the single authoritative interchange that all later MGL
features (parser, validator, compiler, patches, CLI, provider tools) produce or consume.

**Independent Test**: Load each checked-in valid fixture and confirm it is accepted and that its
canonical dump is byte-identical to the fixture; load each invalid fixture and confirm it is
refused with the expected diagnostic code and path.

**Acceptance Scenarios**:

1. **Given** a valid MGL JSON fixture, **When** it is loaded, **Then** it is accepted with no error diagnostics and dumping it again yields identical canonical text.
2. **Given** a document with an unknown field, a wrong type, a missing required field or an unsupported version, **When** it is loaded, **Then** it is refused and each problem is reported with code, JSON path and message.
3. **Given** a document with several independent problems, **When** it is loaded, **Then** all problems (up to a bounded count) are reported in one pass, in deterministic order.

---

### User Story 2 - One canonical model, no competing score (Priority: P1)

A maintainer needs assurance that MGL describes intent and structure only and that the existing
canonical composition remains the one and only score of record (notes, controllers, tracks).

**Why this priority**: The acceptance gate explicitly forbids a second competing canonical score model.

**Independent Test**: A compile-time and test-time check proves the AST reuses the existing tick,
rational and key-signature types and contains no note/controller event storage; the documented
contract states that compilation targets the existing composition.

**Acceptance Scenarios**:

1. **Given** the MGL data model, **When** inspected by the conformance test, **Then** its time and key fields are the existing core types and it declares no note-event or controller-event collection.
2. **Given** the design contract document, **When** read, **Then** it names the existing canonical composition as the compilation target and the MGL AST as a non-authoritative plan for score data.

---

### User Story 3 - Text syntax is a view of the same AST (Priority: P2)

A human writes the readable MGL syntax (for example the `COMPOSITION ... TRACK LEAD { ... }`
form). The contract fixes that the text syntax is versioned and maps one-to-one onto the JSON AST
so that later features (lexer MG-148, parser MG-149) produce exactly the same AST.

**Why this priority**: Defines the forward-compatible boundary for MG-148..MG-166 without
implementing the text parser yet.

**Independent Test**: The contract lists every AST node with its JSON field and its text form; a
fixture pair (text example and expected JSON) is checked in for later features to validate.

**Acceptance Scenarios**:

1. **Given** the contract, **When** a reviewer looks up any AST node, **Then** its JSON field, value domain and text-syntax form are specified.

---

### User Story 4 - Safe by construction (Priority: P2)

A security reviewer needs proof that an MGL document cannot carry executable code, filesystem
paths, shell commands or network locations, and that hostile documents are refused within bounded
resources.

**Why this priority**: MGL documents may come from untrusted provider output (later features).

**Independent Test**: Invalid fixtures with expression-like, path-like and URL-like content in
identifier fields, oversized documents and deeply nested documents are refused with typed diagnostics.

**Acceptance Scenarios**:

1. **Given** a name field containing `../x`, `C:\x`, `http://x` or `$(cmd)`, **When** loaded, **Then** it is refused as an invalid identifier.
2. **Given** a document larger than the size cap or nested deeper than the depth cap, **When** loaded, **Then** it is refused with a resource diagnostic and no crash.

### Edge Cases

- Empty document, JSON that is not an object, JSON parse error (reported with a location-free diagnostic).
- `mgl_version` missing, zero, negative, a string, or newer than supported (refused; no silent upgrade).
- Duplicate keys inside a JSON object are refused (the core JSON parser rejects them).
- Optional fields explicitly set to `null` (refused: optional means omitted).
- Numbers out of representable range (refused at schema level only for type; ranges are MG-150).
- Very long strings or names (bounded).
- Non-ASCII text in titles (allowed as UTF-8); non-ASCII in identifiers (refused).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST define the MGL AST as a versioned data model with version number 1 and a stable identifier field `mgl_version` in its JSON form.
- **FR-002**: The system MUST load MGL JSON documents against a strict closed schema: unknown fields, wrong types, missing required fields and explicit `null` for optional fields are errors.
- **FR-003**: The system MUST refuse documents whose version is absent, invalid or not supported, with a dedicated diagnostic code; it MUST NOT guess or silently migrate.
- **FR-004**: The system MUST produce a deterministic canonical JSON dump of any AST (stable key order, optional fields omitted when unset, normalized value notation), so that load followed by dump is idempotent.
- **FR-005**: Diagnostics MUST carry severity, a stable machine-readable code, a human-readable actionable message, a JSON path for JSON input and a line/column location for text input (text locations are produced from MG-148 onward).
- **FR-006**: Loading MUST collect multiple diagnostics in one pass, bounded by a maximum diagnostic count, in deterministic order.
- **FR-007**: The AST MUST reuse the existing core tick, rational and key-signature types where it represents time or key, and MUST NOT contain note-event, controller-event or rendered-track collections; the existing canonical composition remains the only score of record.
- **FR-008**: Identifier fields (section, theme, track, harmony names, engine and parameter IDs) MUST be restricted to a closed ASCII identifier alphabet with bounded length, which excludes path separators, URL schemes, shell metacharacters and expression syntax.
- **FR-009**: The AST MUST cover the statement families named by the roadmap: composition title, tempo (with optional position), key, meter (with bar), pickup, PPQ, sections, harmony progressions (bars with chords and repeat groups), themes (motif pitches, rhythm durations, development, derivation source) and tracks (engine, role, follow target, register, theme, variation, engine parameters, section scope, channel, program).
- **FR-010**: Duration values MUST have one canonical string notation (reduced fraction of a whole note, optional dots, explicit tuplet ratio) and positions MUST use a 1-based bar number with a 1-based rational beat.
- **FR-011**: The system MUST bound input size (1 MiB), nesting depth (32), element count (100000) and diagnostic count (100) when loading and refuse excess with resource diagnostics.
- **FR-014**: Enumerated values (follow kind, development, key mode) MUST be canonical lowercase strings in JSON.
- **FR-012**: Checked-in valid and invalid schema fixtures MUST be exercised by automated native tests, and a Qt-free check MUST prove the MGL model builds and runs in the core-only configuration.
- **FR-013**: The contract MUST document the readable text syntax form of each AST node and its version marker, as the target for MG-148/MG-149.

### Key Entities

- **MGL Document**: the root plan: version, title, PPQ, pickup, tempo list, meter list, key, sections, harmonies, themes, tracks.
- **Diagnostic**: severity, code, message, JSON path or source location, optional hint.
- **Section / Harmony / Theme / Track**: named, typed plan nodes that refer to each other by name.
- **Duration / Beat position**: exact rational musical time values, converted to integer ticks later (MG-151).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of valid schema fixtures load without errors and re-dump byte-identically.
- **SC-002**: 100% of invalid schema fixtures are refused with the documented diagnostic code at the documented path.
- **SC-003**: A document with at least 5 independent schema errors yields at least 5 diagnostics in one load.
- **SC-004**: Oversized (over cap) and over-deep documents are refused in under one second each without crash.
- **SC-005**: Zero note or controller event collections exist in the MGL data model (conformance test passes), and the core-only configuration builds and runs the MGL check.
- **SC-006**: All historical native tests continue to pass in Debug, Release and core-only configurations.

## Assumptions

- MGL version 1 is the only version; migrations are defined by MG-156.
- Semantic checks (name resolution, registered engines, numeric ranges) belong to MG-150; this feature validates structure and value notation only.
- Pitches are stored as spelled note names (scientific pitch notation, C4 = MIDI 60) to preserve spelling intent.
- Source locations are not part of canonical JSON, so text and JSON inputs yield identical canonical ASTs.
- The existing core JSON parser (bounded, sorted keys) is reused; no new dependency is introduced.
