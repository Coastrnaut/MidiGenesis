# Feature Specification: MG-173 Structured outputs

**Feature Branch**: `main` (spec directory `173-mg-173-structured-outputs`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-173 Structured outputs: Use provider schema-constrained output where supported, otherwise validate bounded JSON and repair. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Invalid semantic plans fail even with schema-valid responses. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. Owner blockers unchanged: enabling a
provider, real keys, spending and the real call (MG-181).

- Q: Where are numeric and length ranges enforced when the provider subset forbids them in the sent schema? → A: The schema sent to the provider (wire schema) omits `minimum`/`maximum`/`minLength`/`maxLength`; the same wire schema is validated locally, and ranges are enforced by the semantic validator (for plans: the existing plan validator). The local validator still supports range keywords for schemas used only locally.
- Q: What does a repair request contain? → A: The previous turns, then an assistant turn with the rejected reply clipped to 2000 characters, then a user turn naming the JSON path and reason and asking for JSON only; the conversation always ends with a user turn (no assistant prefill, which the docs list as incompatible with JSON outputs).
- Q: Which stop reasons end the request without parsing? → A: `refusal` (kind refusal), `max_tokens` and `model_context_window_exceeded` (code `structured.truncated`), and `pause_turn` (code `structured.incomplete`); none is repaired.
- Q: How is enum letter-case drift handled? → A: Before validation, a string whose value differs from exactly one allowed `enum`/`const` value only by letter case is replaced by the schema spelling; ambiguous or unmatched strings fail validation.
- Q: How is the acceptance demonstrated without a real model? → A: Core tests use the scripted provider declaring structured-output support with five schema-valid but semantically invalid plans (tempo 999, unknown engine, 0 bars, unknown instrument, 17 tracks) and count provider calls; a Qt test checks the Claude request body carries `output_config.format` against a 127.0.0.1 mock.

### Amendment 2026-11-30 (engine catalogue)

Trigger: the MG-128 real local run (`.autonomy/evidence/MG-128/real-run/20261130T180734Z/`) returned schema-valid
plans whose `tracks[].engine` ids were invented, because the plan prompt asked for a "catalog strategy id" without
listing any and the schema left the field free text; every repair failed the same way. Defaults chosen:

- Q: How does the model learn the valid engine ids? -> A: `planSystemPrompt(prompt)` lists, for every track role, at
  most 8 (`kMaxEngineIdsPerRole`) ids from `planEngineCatalog(prompt)`: the strategy of the genre preset named in the
  prompt, then the strategies all genre presets use for the role, then the planner default for the role, then
  registry strategies that declare the role (registry order). Every id is an enabled `GeneratorRegistry::builtin()`
  member; the list is deterministic for a prompt. `planSystemPrompt()` is the genre-neutral catalogue.
- Q: Is the engine constrained in the schema? -> A: Yes, `planOutputSchema(prompt)` sets `tracks[].engine` to an
  `enum` of the catalogue union (sorted). Per-role variants would need `anyOf` over track objects and would exceed
  the documented 24 optional-parameter limit, so the enum is the union; the optional/union counts stay 8/0 and the
  schema stays within the documented subset. The semantic validator is unchanged and still rejects any id outside
  the registry; the offline fallback is unchanged.
- Q: What does a repair say about a bad engine? -> A: `requestStructured` accepts an optional repair hint; for plans,
  `engineRepairHint` names each rejected engine id (at most 4 tracks; id clipped to 64 characters and reduced to
  id characters) with the allowed ids for that track's role, appended to the repair turn. The legacy `requestPlan`
  path uses the same prompt and hint.
- Note: an unknown engine id is now a schema violation (`/tracks/N/engine`), no longer a schema-valid semantic
  fault; the semantic-failure fixture list keeps four plans (tempo, bars, instrument, 17 tracks) and the engine
  rejection by `planFromJson` is tested directly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A model plan is only used when it is truly valid (Priority: P1)

When the user asks a model provider for a song plan, MidiGenesis asks for output that follows a published
plan schema. Even if the reply matches the schema perfectly, the plan is used only after the musical
(semantic) checks pass: a known genre preset, tempo within range, known engines and instruments, bar
counts and track counts within bounds. A schema-valid but musically invalid plan is never used.

**Why this priority**: This is the acceptance criterion; schema conformance alone cannot guarantee a
plan the composition engine can execute safely.

**Independent Test**: A scripted provider that declares structured-output support returns
schema-valid replies with semantically invalid values; the request fails with the semantic reason and
no plan is returned.

**Acceptance Scenarios**:

1. **Given** a provider that supports constrained output, **When** a plan is requested, **Then** the request carries the plan schema as the output format.
2. **Given** every reply is schema-valid but has tempo 999 (or an unknown engine, or 0 bars), **When** the request completes, **Then** it fails with the semantic reason after the bounded number of attempts and no plan is produced.
3. **Given** the first reply is semantically invalid and the second valid, **When** the request completes, **Then** the second plan is used and the report lists one repair.

---

### User Story 2 - Providers without constrained output still give safe results (Priority: P1)

For a provider that cannot constrain its output (for example some local servers), the schema is
described in the instructions; the reply is parsed with size and depth bounds, validated against the
same schema and the same semantic checks, and a bounded repair request explains what was wrong.

**Why this priority**: Local providers are optional but supported; their output is less reliable.

**Independent Test**: A scripted provider without constrained output returns prose-wrapped JSON,
oversized replies, deeply nested JSON and schema-violating JSON.

**Acceptance Scenarios**:

1. **Given** prose around a valid JSON plan, **When** parsed, **Then** the plan is extracted and accepted.
2. **Given** a reply larger than the size bound or nested deeper than the depth bound, **When** parsed, **Then** it is rejected without being interpreted.
3. **Given** a reply missing a required field or with an extra field, **When** validated, **Then** a repair request names the schema path and problem; after the attempt bound, the request fails.

---

### User Story 3 - Honest handling of refusals and truncation (Priority: P2)

A refusal is reported as a refusal and is not repaired; a truncated reply (token limit or context
window) is reported as truncated and is not parsed as if complete.

**Why this priority**: The official documentation states that refusals and token-limit truncation can
produce output that does not match the schema.

**Independent Test**: Scripted refusal and max-tokens responses.

**Acceptance Scenarios**:

1. **Given** a refusal, **When** received, **Then** the request fails with kind refusal after one attempt.
2. **Given** a reply stopped by the token limit, **When** received, **Then** the request fails with a truncation reason after one attempt and nothing is parsed.

---

### User Story 4 - Schemas the provider can actually compile (Priority: P2)

Before a schema is sent as a constraint, MidiGenesis checks it against the provider's documented
schema subset and complexity limits and refuses locally, without sending, if it would be rejected.

**Why this priority**: Avoids paid round trips that fail with 400 errors.

**Independent Test**: A table of schemas using unsupported features (non-false additional properties,
`oneOf`, `not`, external references, recursion, too many optional or union parameters).

**Acceptance Scenarios**:

1. **Given** the plan schema, **When** checked, **Then** it is accepted.
2. **Given** each unsupported schema, **When** a constrained request is made, **Then** it fails locally with an "unsupported schema" reason and the provider receives nothing.

### Edge Cases

- Empty reply, reply with only prose, reply with several JSON objects (the first object is used for unconstrained providers; constrained replies must be exactly one JSON value).
- Duplicate keys, non-UTF-8, numbers out of 64-bit range: rejected by the bounded parser.
- Enum values that differ only in letter case (documented provider caveat): normalised to the schema's spelling when exactly one case-insensitive match exists; otherwise rejected.
- Provider transport failures (offline, consent required, timeout): reported unchanged, never repaired.
- Repair requests never resend more than a bounded excerpt of the rejected reply.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST validate JSON values against a documented JSON-Schema subset: `type` (including type lists), `enum`, `const`, `properties`, `required`, `additionalProperties: false`, `items`, `minItems`/`maxItems`, `minimum`/`maximum`, `minLength`/`maxLength`, `anyOf`, local `$ref` to `$defs`/`definitions`, with bounded depth and node count; violations report a JSON path and a reason.
- **FR-002**: The system MUST check a schema intended as a provider constraint against the documented provider subset (objects declare `additionalProperties: false`; no `oneOf`, `not`, external `$ref`, recursion, numeric or string-length constraints in the wire schema) and limits (at most 24 optional parameters, 16 union-typed parameters) and refuse locally when violated.
- **FR-003**: When the provider declares structured-output support, requests MUST carry the schema as the output format; otherwise the schema MUST be described in the system instructions.
- **FR-004**: Replies MUST be parsed with a size bound (default 256 KiB) and depth bound (default 32); constrained replies must be exactly one JSON value; unconstrained replies use the first JSON object.
- **FR-005**: Every parsed value MUST pass schema validation and then a caller-supplied semantic validator before it is returned; semantic failure MUST fail the request even when the schema passed.
- **FR-006**: Schema or semantic failures MUST trigger at most a bounded number of repair attempts (default: 2 attempts in total); each repair appends the rejected reply excerpt (bounded) and the reason; after the bound the request fails with the last reason.
- **FR-007**: Refusal, truncation (`max_tokens`, `model_context_window_exceeded`) and `pause_turn` stop reasons, and any provider failure, MUST end the request without repair or parsing.
- **FR-008**: A plan schema MUST be published for the song plan and the plan path MUST use the existing plan validator as the semantic check.
- **FR-009**: Results MUST report attempts, whether the provider constrained the output, each failure reason, and the last provider response (for usage); provider output stays labelled nondeterministic.
- **FR-010**: Studio planning with Claude MUST use the structured plan request, falling back to the offline planner (never another remote provider) on failure.

### Key Entities

- **Schema subset / provider subset report**: which keywords and limits apply; optional/union counts.
- **Structured result**: value, attempts, constrained flag, failure list, final failure.
- **Plan schema**: the published schema for song plans (wire-safe subset).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of schema-valid but semantically invalid plan fixtures (at least 5 distinct semantic faults) fail; 0 plans are returned for them.
- **SC-002**: At least 15 schema-validator fixtures (valid and invalid) produce the expected verdict and path.
- **SC-003**: At least 6 unsupported-schema fixtures are refused locally with 0 provider calls.
- **SC-004**: Refusal and truncation fixtures end after exactly 1 provider call.
- **SC-005**: The number of provider calls never exceeds the attempt bound in any test.
- **SC-006**: No real network call is made; the Claude wire shape is checked against a 127.0.0.1 mock.

## Assumptions

- Autonomous run; documented reversible defaults, not owner approval. Real-provider validation is MG-181 (owner-blocked).
- Provider facts come from the official structured-outputs, strict tool use and stop-reason pages (fetched 2026-11-30, recorded in research.md); they are living documents.
- Non-goals: tool-use loop (MG-174), streaming (MG-175), MGL patch validation (MG-150/MGL owner), budgets (MG-176).
- The repair default (2 attempts total) mirrors the existing plan retry default.
