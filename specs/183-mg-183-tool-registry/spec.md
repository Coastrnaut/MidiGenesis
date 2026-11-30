# Feature Specification: MG-183 Tool registry

**Feature Branch**: `worktree-agent-a5acff6114b76b712` (spec directory `183-mg-183-tool-registry`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-183 Tool registry: Define stable name, description, JSON input/output schemas, capabilities and side-effect class. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Registry schema and duplicate name checks. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers.

- Q: What is the closed capability set? → A: `mgl.read` (parse/validate/format MGL text supplied in arguments),
  `score.read` (read a session project's score), `catalog.read` (engine/metric catalogs), `workspace.session` (open/close
  sessions, list projects by opaque id), `candidate.write` (create temporary in-memory candidates), `project.mutate`
  (transactional change of a session project). Defence in depth: a capability or tool name containing any of the tokens
  `shell`, `exec`, `process`, `spawn`, `cmd`, `file`, `path`, `fs`, `dir`, `net`, `http`, `url`, `socket`, `download` (as a
  dot/underscore-separated segment) is refused even if someone adds it to the set.
- Q: Which JSON Schema subset is supported? → A: Keywords `type` (single type: object, array, string, integer, number, boolean,
  null), `properties`, `required`, `additionalProperties` (input schemas: must be `false` on every object), `items`, `enum`
  (scalars), `minimum`, `maximum`, `minLength`, `maxLength` (input: mandatory on every string, ≤ 1 MiB), `minItems`,
  `maxItems` (input: mandatory on every array, ≤ 10000), `pattern` (ECMAScript subset compiled at registration, input strings
  must also have `maxLength`), `description`, `title`, `default`, `$schema` (only `https://json-schema.org/draft/2020-12/schema`).
  Any other keyword (`$ref`, `anyOf`, `oneOf`, `allOf`, `not`, `if`, `$defs`, `format`, …) refuses the registration. Schema
  depth ≤ 16; property count ≤ 64 per object.
- Q: How are side-effect classes advertised? → A: `read_only` → annotations `readOnlyHint: true, destructiveHint: false,
  idempotentHint: true, openWorldHint: false`; `candidate_write` → `readOnlyHint: false, destructiveHint: false,
  idempotentHint: false, openWorldHint: false`; `project_mutation` → `readOnlyHint: false, destructiveHint: true,
  idempotentHint: false, openWorldHint: false`. The class itself is exported under the tool's `_meta`
  `"io.midigenesis/sideEffect"` together with `"io.midigenesis/capabilities"` and `"io.midigenesis/version"` (vendor-prefixed
  `_meta` keys are permitted by the base protocol). Consistency rule: `read_only` ⇒ holds neither `candidate.write` nor
  `project.mutate`; `candidate_write` ⇒ holds `candidate.write` or `workspace.session` (session open/close change in-memory
  server state only) and not `project.mutate`; `project_mutation` ⇒ holds `project.mutate`.
- Q: How many validation issues are reported, and how? → A: At most 20, each `{path: JSON pointer, message}` in document order;
  argument documents are additionally bounded by the transport (1 MiB, depth 64). Tool execution errors carry them in
  `structuredContent.errors` with `isError: true`.
- Q: What are the registry schema and the export? → A: `docs/mcp/tool-registry.schema.json` (expressed in the same supported
  subset, so the product validator checks it) describes the export document `{"schema":"midigenesis.mcp-tool-registry",
  "version":1,"tools":[...]}` where each tool has `name`, `title`, `description`, `version`, `sideEffect`, `capabilities`,
  `inputSchema`, `outputSchema`, `annotations`. Tests validate the built-in export and the export of a test registry against it.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every tool is a typed, described contract (Priority: P1)

A model client (Claude Desktop, Claude Code) discovers MidiGenesis tools and must see, for each one, a stable name, a
human-readable description, a machine-checkable input schema, an output schema, what it is allowed to touch (capabilities) and
whether it only reads, writes a temporary candidate or mutates a project (side-effect class), so the user and the model can
judge a call before approving it.

**Why this priority**: The tool contract is what the MCP server (MG-184) lists and what every later tool (MG-185..MG-201)
registers against; without it nothing can be exposed safely.

**Independent Test**: Export the registry as a document and check it against the published registry schema; every tool has all
mandatory fields and its derived behaviour hints match its side-effect class.

**Acceptance Scenarios**:

1. **Given** the built-in registry, **When** it is exported, **Then** the document validates against the published registry
   schema and lists tools in a deterministic (name-sorted) order.
2. **Given** a tool with side-effect class "read only", **Then** it is advertised as read-only, non-destructive and closed-world;
   a "project mutation" tool is advertised as destructive.
3. **Given** arguments that violate a tool's input schema (missing required field, wrong type, unknown field, too long, out of
   range, wrong pattern), **When** they are validated, **Then** each violation is reported with its location and the call is
   not executed.

---

### User Story 2 - Unsafe or ambiguous registrations are refused (Priority: P1)

A developer adding a tool must not be able to register a second tool with the same name, a tool with an invalid or confusable
name, an unbounded or unsupported schema, an unknown capability, or any shell, file-system or network capability.

**Why this priority**: The acceptance of this feature is "registry schema and duplicate name checks"; the round-2 security
requirement is a tool server with no shell, file-system or network tools (threat T03).

**Independent Test**: Attempt each invalid registration; each is refused with a specific error and the registry is unchanged.

**Acceptance Scenarios**:

1. **Given** a registered tool, **When** another tool with the same name (or the same name in different letter case) is added,
   **Then** it is refused as a duplicate and the first tool stays.
2. **Given** a name with spaces, uppercase letters, leading digits, more than 64 characters or other characters outside the
   allowed set, **Then** it is refused.
3. **Given** a capability outside the closed musical capability set, or one naming shell, process, file, path or network
   access, **Then** the registration is refused.
4. **Given** an input schema whose strings lack a length bound, whose arrays lack an item bound, whose objects allow unknown
   fields, or that uses unsupported keywords (references, combinators), **Then** the registration is refused.

---

### User Story 3 - Tools return validated structured results (Priority: P2)

A client relies on each tool's output schema; the server must never return structured content that violates it.

**Independent Test**: Invoke a built-in tool through the registry; its structured result validates against its output schema and
a handler that returns non-conforming output is turned into an error result instead of being passed on.

### Edge Cases

- Empty registry exports an empty tool list and still validates.
- Deeply nested or very large argument documents are refused within bounds (depth and size limits) without crashing.
- Integer arguments given as fractional numbers, booleans given as strings, `null` for required fields: all refused.
- A description containing control characters or longer than 1024 characters is refused at registration.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every tool MUST declare a stable name, a title, a description, a schema version, an input schema, an output schema,
  a non-empty capability list and exactly one side-effect class (read only, candidate write, project mutation).
- **FR-002**: Tool names MUST be 1..64 characters of lowercase letters, digits, underscore and dot, start with a letter, use dots
  only between segments, and be unique within the registry including case-insensitive comparison.
- **FR-003**: Capabilities MUST come from a closed set of musical/workspace capabilities; shell, process, file-system, path and
  network capabilities MUST NOT exist and MUST be refused.
- **FR-004**: Side-effect class and capabilities MUST be consistent (read-only tools hold no write capability; mutation tools
  hold the project-mutation capability) and the advertised behaviour hints MUST be derived from the class.
- **FR-005**: Input schemas MUST use only a documented, bounded subset of JSON Schema: object roots with closed properties,
  bounded strings and arrays, numeric ranges, enumerations and patterns; anything else MUST be refused at registration.
- **FR-006**: Tool arguments MUST be validated against the input schema before any handler runs; violations MUST be reported
  with their location (up to a bounded number) and MUST prevent execution.
- **FR-007**: Structured tool results MUST be validated against the output schema; a violation MUST become an error result.
- **FR-008**: The registry MUST export a deterministic document, and a published registry schema MUST describe that document; an
  automated test MUST validate the export against it.
- **FR-009**: The built-in registry MUST contain only typed musical tools; this feature registers MGL validation and canonical
  formatting (read only), later features add more.

### Key Entities

- **Tool specification**: name, title, description, version, input schema, output schema, capabilities, side-effect class,
  derived annotations, handler.
- **Registry**: ordered collection of tool specifications keyed by name; export document.
- **Validation issue**: location (JSON pointer), message.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of built-in tools validate against the registry schema and have output conforming to their output schema in
  tests.
- **SC-002**: 100% of the invalid-registration cases (duplicate, case-duplicate, at least 6 bad names, unknown and forbidden
  capabilities, inconsistent side effects, at least 6 unbounded/unsupported schemas) are refused with the registry unchanged.
- **SC-003**: At least 15 invalid-argument cases are rejected before execution with a located message.
- **SC-004**: All existing tests remain green in Debug, Release and core-only builds.

## Non-goals

- No transport or server loop (MG-184), no sessions or project tools (MG-185), no inspection/editing tools (MG-186+).
- No full JSON Schema 2020-12 implementation; no `$ref`, combinators or remote schemas.
- No per-tool permission prompts or user approval UI (MG-196).

## Assumptions

- Builds on MG-182 (`mg_mcp`, protocol constants) and the existing bounded JSON value of the core.
- Tool names are stricter than the MCP recommendation (which also allows uppercase and hyphen) to avoid confusable names.
