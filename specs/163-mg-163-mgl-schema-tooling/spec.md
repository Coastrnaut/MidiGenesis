# Feature Specification: MG-163 MGL schema tooling

**Feature Branch**: `worktree-agent-aa9a42e42997b4240` (spec directory `163-mg-163-mgl-schema-tooling`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-163 MGL schema tooling: Generate JSON schema and concise model-facing examples from canonical contracts. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Schema version/hash pinned; examples tested by compiler. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers (offline, no new dependency).

- Q: What exactly is pinned, and how? → A: Schema identifier `urn:midigenesis:mgl:1`, revision `kMglSchemaRevision = 1` (MGL v1
  with additions §9.1-§9.5), canonical text = sorted-key 2-space JSON dump + LF newline; `kMglSchemaSha256` (hex of that text)
  is a constant in the core header. A unit test recomputes it; the model reference text has its own pinned
  `kModelReferenceSha256`. A schema change requires bumping the revision and both hashes in the same change.
- Q: Where do the generated artifacts live and how is drift caught? → A: Checked-in copies `docs/mgl/mgl-1.schema.json` and
  `docs/mgl/model-reference.md`; CTest runs `midigenesis mgl schema` / `mgl examples` into the build tree and compares with the
  checked-in copies ignoring line endings.
- Q: What is the source of truth the schema is generated from? → A: A single field table in core that mirrors the closed
  loader (contract §3, §9) and the notation checks; tests prove agreement both ways: every loadable fixture/example and a
  maximal plan (every optional field set) are schema-valid, schema-level invalid fixtures are rejected, and each value pattern
  agrees with the matching notation check (`isIdentifier`, `isPitchName`, `isPitchClassName`, `isChordSymbol`/`isRomanNumeral`,
  duration/beat parsers) on a corpus. Constraints a schema cannot express (power-of-two denominators, numeric ranges, cross
  references, title byte length vs code points) stay loader/semantic rules and are listed in the schema `description`.
- Q: How is schema validation tested without a third-party validator? → A: A small Qt-free validator for the draft 2020-12
  subset the schema uses (`type`, `properties`, `required`, `additionalProperties: false`, `items`, `prefixItems` not used,
  `minItems`, `enum`, `const`, `pattern`, `minLength`/`maxLength`, `minimum`/`maximum`, `oneOf`, `$ref` to `$defs`), with its own
  unit tests on hand-written cases; unsupported keywords in a schema are reported, never ignored silently. Diagnostics use
  `mgl.jsonschema.*` codes with JSON-pointer paths.
- Q: What do "examples tested by compiler" require per example? → A: parse (no errors) → `previewCompile` ok → `compile` with
  seed 1 twice, identical canonical composition JSON → `formatText` equals the example text exactly → JSON form validates
  against the schema and loads to the same AST. 8 examples minimum, each ≤ 20 lines, original.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Machine-readable schema of the plan language (Priority: P1)

An integrator (a tool author, or the assistant layer that later asks a language model for plans) obtains a standard JSON
Schema describing every field of an MGL version 1 JSON plan: names, types, required fields, enumerations, value patterns
and closed objects. The schema carries an explicit schema version and a content hash that the product pins, so any change to
the schema is a deliberate, reviewed version change.

**Why this priority**: Structured-output requests and external validators need the schema; pinning prevents silent drift.

**Independent Test**: Export the schema, compare it with the checked-in copy, recompute its hash and compare with the pinned
value; validate every valid fixture plan (accepted) and the schema-level invalid fixtures (rejected) against it.

**Acceptance Scenarios**:

1. **Given** the product, **When** the schema is exported twice, **Then** both exports are byte-identical and hash to the
   pinned value.
2. **Given** any plan the product loads, **When** validated against the schema, **Then** it is accepted (the schema never
   rejects a loadable plan).
3. **Given** a plan with an unknown field, a missing required field, a wrong type, a null value or an invalid enumeration,
   **When** validated against the schema, **Then** it is rejected with the path of the offending value.
4. **Given** a change to the schema content without a version/hash update, **Then** the automated tests fail.

---

### User Story 2 - Concise model-facing examples (Priority: P1)

A language-model prompt author gets a short reference: the language rules in a few lines plus a small set of original,
canonical example plans (text and JSON) covering the main constructs. Every example is proven by the compiler: it loads,
validates, previews, compiles deterministically, formats to itself and matches the schema.

**Why this priority**: Models learn the format from examples; a wrong example teaches wrong plans.

**Independent Test**: For every example: parse, validate, compile twice with a fixed seed (identical output), format equals
the example, JSON form validates against the schema.

**Acceptance Scenarios**:

1. **Given** the example set, **When** each is compiled, **Then** all succeed with no error diagnostics and identical results
   for the same seed.
2. **Given** the model reference document, **When** regenerated, **Then** it equals the checked-in copy and its hash is pinned.

---

### User Story 3 - Command-line export (Priority: P2)

A user prints or writes the schema and the model reference from the command line, offline.

**Independent Test**: Run the export commands and compare with the checked-in files.

### Edge Cases

- Plans using every optional field (maximal plan) must be accepted.
- Values the schema cannot express (duration denominator must be a power of two, numeric ranges, cross references) are
  documented as loader/validation rules, not schema rules; the schema must not claim them.
- Deeply nested harmony repeat groups (recursive definition).
- Legacy (version 0) plans are not MGL 1 and are rejected by the schema (they migrate first).
- Line-ending differences of checked-in copies (CRLF checkouts) must not fail the drift check.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The product MUST generate a JSON Schema (draft 2020-12) for MGL version 1 JSON plans covering all fields of
  contract §3 and §9 additions, with closed objects, required fields, enumerations and value patterns.
- **FR-002**: The schema MUST carry an identifier, a schema revision number and be serialized canonically; its SHA-256 MUST be
  pinned in the product and checked by tests.
- **FR-003**: The schema MUST accept every plan the loader accepts (soundness) and reject the schema-level error classes
  (unknown field, missing field, null, wrong type, invalid enumeration, invalid identifier/pitch/chord/duration syntax, empty
  required arrays, over-long identifiers and titles, unsupported version).
- **FR-004**: Value patterns MUST agree with the language's own notation checks on a test corpus.
- **FR-005**: The product MUST provide at least 8 original, concise, canonical example plans across the main constructs
  (sections, harmony with numerals and cadences, themes and transforms, phrases, tracks with engines and overrides, exact
  note patches, meters/tempo changes, pickup).
- **FR-006**: Every example MUST load, validate, preview, compile deterministically, format to itself and validate against the
  schema in automated tests.
- **FR-007**: The product MUST generate a concise model-facing reference (rules summary + examples + schema id/revision/hash);
  its hash MUST be pinned.
- **FR-008**: The command line MUST export the schema and the reference; checked-in copies MUST match the generated output.
- **FR-009**: Schema generation and validation MUST run without GUI dependencies or network access.
- **FR-010**: Existing fixtures, contracts, tests and gates MUST remain unchanged.

### Key Entities

- **Schema**: identifier, revision, canonical JSON text, SHA-256.
- **Model example**: id, one-line purpose, canonical text.
- **Model reference**: generated text bundling rules, examples and the schema pin.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of valid fixture plans and examples are accepted by the schema; 100% of schema-level invalid fixtures are
  rejected.
- **SC-002**: 100% of examples compile without errors and reproduce identically for the same seed.
- **SC-003**: A one-character change to the schema or reference text fails the pinned-hash tests.
- **SC-004**: All historical tests remain green in Debug, Release and core-only builds.

## Non-goals

- No network retrieval of schemas or meta-schemas; no model calls.
- The schema does not replace semantic validation (ranges, references, theory).
- No new language syntax.

## Assumptions

- Builds on the MG-147 loader (closed schema) and the MG-152..MG-156 additions; examples are original (no copied music).
