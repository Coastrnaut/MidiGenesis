# Feature Specification: MG-156 Canonical formatter

**Feature Branch**: `worktree-agent-adefbcd3f17585aff` (spec directory `156-mg-156-canonical-formatter`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-156 Canonical formatter: Implement deterministic JSON and text formatting, comments/metadata policy and version migrations. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Parse-format-parse equals AST; old versions migrate or refuse. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: Which "old version" exists to migrate? → A: MGL 1 is the only MGL version ever released. The real predecessor is the round-1 AI song-plan JSON (`ai::SongPlan`: `title`, `genre`, `tempo`, `key {tonic 0..11, scale}`, `meter [n, d]`, `sections [{label, type, bars, energy, harmony?}]`, `tracks [{role, engine, instrument?, notes?}]`, `mood`, `themes`, `provenance`), identified by having no `mgl_version` and that field signature; it is treated as format version 0 and migrated to MGL 1. Documents declaring `mgl_version` < 0, 0 (explicitly), or > 1, a non-integer version, or a versionless document that is not a legacy plan are refused. The step registry is injectable so tests can prove multi-step chaining without inventing released versions.
- Q: What does the v0 → v1 migration produce? → A: title; one tempo; key with a spelled tonic (flat/sharp by the key's convention) and mode = scale; one meter; sections (label → identifier name, type, bars, energy); each section's roman-numeral harmony string → a harmony `<name>_harmony` with one roman numeral per bar, referenced by the section; tracks named after their role (`LEAD`, `LEAD_2`, ...) with role, engine and instrument. Dropped: `genre`, `mood`, `themes`, `provenance`, track `notes` — each reported as `mgl.migrate.dropped_field` (note). Values that cannot become valid MGL (labels that are not identifiers, unknown roles) refuse the migration (`mgl.migrate.invalid_legacy`).
- Q: What is the canonical text layout? → A: `MGL 1`; then COMPOSITION, PPQ, PICKUP, KEY, TEMPO*, METER*, SECTION*, HARMONY*, THEME*, PHRASE*, TRACK*, PATCH*, each statement on its own line in document order within its kind; block items in a fixed order separated by `; ` on one line; uppercase keywords and enum words (`KEY D_MINOR`, `TYPE INTRO`); numbers in shortest exact decimal (no exponent); strings with escapes for `"`, `\`, control characters; LF line endings and one trailing newline. Default-valued forms are printed explicitly where the text could otherwise mean something else (harmony name, FOLLOW HARMONY target, CLEAR target).
- Q: How are values the text cannot express handled? → A: Refused with `mgl.fmt.unrepresentable` and the JSON path: numbers needing more than 18 integer or fraction digits, `energy_to` without `energy`, transforms with arguments that do not match their operation, names that the grammar only accepts as identifiers but which are keywords. JSON inputs are normalized on load where two forms mean the same (a `clear` patch operation without `target` loads as `all`), so the canonical forms agree.
- Q: How is acceptance demonstrated? → A: All MGL fixtures (valid, text, harmony, motif, arrangement, patch) plus a seeded generator of 1,000 random valid plans covering every construct: parse(format(p)) = p and format idempotence; a hand-written golden canonical text for the reference plan; migration fixtures `tests/fixtures/mgl/format/legacy_*.json` with hand-written oracles and a refusal manifest; comment counting from the lexer.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One canonical text form for every plan (Priority: P1)

A composer, a reviewer or an assistant writes MGL plans in many styles (spacing, keyword case, item
order, implicit defaults). MidiGenesis prints any valid plan in one canonical text layout, so that
formatting a plan and parsing it back yields exactly the same plan, and formatting twice changes
nothing.

**Why this priority**: The acceptance criterion is "parse-format-parse equals AST".

**Independent Test**: For every fixture plan and 1,000 generated plans: format, parse, compare with the original plan; format again and compare texts.

**Acceptance Scenarios**:

1. **Given** the reference plan written loosely (lowercase enums, extra blank lines, items in any order), **When** formatted, **Then** the output equals a hand-written canonical text byte for byte.
2. **Given** any valid plan, **When** formatted and parsed back, **Then** the plan is identical.
3. **Given** a plan containing a value the text form cannot express exactly, **Then** formatting is refused with a diagnostic naming the field (never a silently different plan).

---

### User Story 2 - Deterministic JSON (Priority: P1)

The same plan always produces the same canonical JSON (sorted keys, fixed indentation), and text and
JSON forms convert into each other losslessly.

**Why this priority**: JSON is the interchange form for tools and assistants.

**Independent Test**: Text → JSON → text → JSON for every fixture: both JSON outputs are byte-identical; formatting in a different order of loading gives identical bytes.

**Acceptance Scenarios**:

1. **Given** a text plan, **When** converted to canonical JSON and back to text, **Then** the text equals the canonical text of the original.

---

### User Story 3 - Old versions migrate or are refused (Priority: P1)

Plans written for an older format are converted to the current version with every change reported;
plans in a newer or unknown version are refused with a clear reason, never guessed.

**Why this priority**: The acceptance criterion is "old versions migrate or refuse".

**Independent Test**: Feed fixtures of every supported old format, unsupported old versions, newer versions, malformed version fields and documents without a version; check migrated output against hand-written oracles and refusal codes.

**Acceptance Scenarios**:

1. **Given** a legacy plan from the pre-MGL plan format, **When** migrated, **Then** the result is a valid current plan equal to the hand-written oracle, and each field that could not be carried over is reported.
2. **Given** a plan declaring a newer version, **Then** it is refused naming both versions.
3. **Given** a current-version plan, **Then** migration leaves it unchanged.

---

### User Story 4 - Comments and metadata policy (Priority: P2)

A composer formats a plan that contains comments. The policy is explicit: comments carry no meaning
and are not kept by the canonical form; the formatter reports how many were dropped so nobody loses
notes silently. Plan metadata (the title) is kept exactly.

**Why this priority**: Named scope; prevents silent loss.

**Independent Test**: Format a commented plan; check the comment count report and that the title (including non-ASCII characters and escapes) survives.

### Edge Cases

- Empty blocks, plans with only a header, harmonies with nested repeat groups, every MG-152..155 construct.
- Names that are also keywords, enharmonic and accidental spellings, negative numbers, fractional and tuplet durations, numbers with many digits.
- Titles with quotes, backslashes, tabs, newlines and non-ASCII characters.
- A JSON document whose `mgl_version` is missing, not an integer, zero, negative or larger than the current version.
- Migration of a legacy plan with fields that have no current equivalent (free text, genre, mood) and with values that cannot become identifiers.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST print any valid plan as canonical text in a fixed, documented layout (statement order, item order, keyword case, number and string spelling, indentation, line endings).
- **FR-002**: Parsing the canonical text of a plan MUST give a plan identical to the original; formatting is idempotent.
- **FR-003**: When a plan holds a value the text form cannot represent exactly, formatting MUST be refused with a stable code and path.
- **FR-004**: Canonical JSON MUST be deterministic and lossless between text and JSON forms; equivalent JSON inputs normalize to the same bytes.
- **FR-005**: The system MUST detect a document's format version and migrate supported older versions step by step to the current version, reporting every applied step and every dropped or transformed field.
- **FR-006**: Newer, unknown, malformed or unsupported versions MUST be refused with stable codes; no document is ever silently reinterpreted.
- **FR-007**: Comments MUST NOT be part of the plan; formatting a source with comments MUST report how many were dropped; the title MUST be preserved exactly.
- **FR-008**: Existing MGL fixtures, canonical JSON and diagnostics MUST remain unchanged.
- **FR-009**: Formatting and migration MUST be available in the core-only build and perform no I/O.

### Key Entities

- **Canonical text**: the single printed form of a plan.
- **Format result**: canonical text or JSON, plus diagnostics (refusals, dropped comments).
- **Migration step**: from-version, to-version, name, transformation.
- **Migration result**: detected version, applied steps, current-version document, diagnostics.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of fixture plans (all MGL fixture folders) and 1,000 generated plans satisfy parse(format(plan)) = plan and format(parse(format(plan))) = format(plan).
- **SC-002**: The reference plan's canonical text equals a hand-written golden text byte for byte.
- **SC-003**: Text ↔ JSON conversion is byte-stable for 100% of fixtures.
- **SC-004**: 100% of migration fixtures match their oracle or their expected refusal code.
- **SC-005**: All historical tests and fixtures remain green in Debug, Release and core-only builds.

## Assumptions

- MGL version 1 (with the optional MG-152..155 additions) is the current version.
- Non-goals: preserving comment text or layout, pretty-printing options, editor integration, migration of composition (score) files (already handled by the score module), automatic upgrade of documents on disk.
