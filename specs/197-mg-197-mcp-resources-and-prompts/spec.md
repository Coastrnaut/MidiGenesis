# Feature Specification: MG-197 MCP resources and prompts

**Feature Branch**: `worktree-agent-a6be11ea8ebfa5468` (spec directory `197-mg-197-mcp-resources-and-prompts`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-197 MCP resources and prompts: Expose versioned MGL guide, engine catalog and composer workflow
through supported protocol. Define prioritized user stories, non-goals, constraints, error paths, and measurable acceptance: Host
capability detection and prompt injection boundaries. Use existing MidiGenesis code and preserve historical gates."

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults, not owner approvals. No genuine blockers. Protocol facts verified on the official
pages for both pinned revisions (see research.md, accessed 2026-11-30).

- Q: Which resources exist and how are they versioned? -> A: Custom scheme `midigenesis://` (no `file:`/`https:`):
  `midigenesis://guide/mgl/v1` (text/markdown, `mgl::modelReference()`, MGL 1, reference SHA-256 in the description),
  `midigenesis://schema/mgl/v1` (application/schema+json, `mgl::mglSchemaText()`, schema revision 1),
  `midigenesis://catalog/engines/v1` (application/json: id, name, version, category, roles, parameters of every enabled registered
  strategy), `midigenesis://guide/composer-workflow/v1` (text/markdown, original workflow text). Template
  `midigenesis://session/{session_id}/project/{project_id}/summary` (application/json: title, revision, tracks with name/role/notes,
  sections with name/bars, key, meter, tempo). Every static resource lists `size`; each URI's version segment changes when its
  content contract changes.
- Q: Which errors are returned and in which era? -> A: Unknown/invalid URI, unknown prompt, missing/unknown/oversized argument and
  non-empty cursor -> `-32602` (2026-07-28: MUST for unknown resources; 2025-11-25 suggests `-32002` but the server's six-code policy
  keeps `-32602` in both eras and the 2026-07-28 page tells clients to accept either; documented deviation). Permission-denied reads
  -> `-32602` with `data.reason` `mcp.permission.denied`. `resources/subscribe`, `resources/unsubscribe`, `subscriptions/listen`,
  `completion/complete` -> `-32601`.
- Q: What are the prompts and their argument limits? -> A: `compose_with_midigenesis` (goal required, 1..1000 chars; style
  optional, 1..80), `review_candidate` (session_id, project_id, candidate_id required, opaque id patterns), `learn_mgl` (no
  arguments; embeds the MGL guide resource). Argument values: strings only, C0 control characters other than newline and tab
  refused, `<`, `>` and `&` escaped as `&lt;`, `&gt;`, `&amp;` inside `<user_data name="...">...</user_data>` blocks, followed by
  the fixed instruction that the block is data. Fixed texts never ask to write files, grant permissions or apply candidates.
- Q: How is host capability detection shown? -> A: `server/discover` and `initialize` announce `resources: {subscribe: false,
  listChanged: false}` and `prompts: {listChanged: false}` alongside tools; the server serves the methods to any host and never
  depends on client capabilities. Modern results carry `resultType`, server info `_meta` and the caching hints `ttlMs` and
  `cacheScope` (public for static lists and resources, private with ttl 0 for project summaries); legacy results carry neither.
  Tool `guide.read` (read only, `catalog.read`; `uri` enum of the static resources) returns the same text for tools-only hosts.
- Q: How are the goldens affected? -> A: initialize/discover lines change by the added capabilities (and instructions), legacy
  `resources/list` (previously "method not found") now returns the list, tools/list adds `guide.read`; a new modern session fixture
  `resources_2026-07-28.in.jsonl` with CTest `mcp.stdio_resources` covers lists, reads, prompts, injection and errors.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read versioned reference material as resources (Priority: P1)

A host that supports MCP resources lists the server's resources and reads them: the MGL guide (rules and canonical examples), the
MGL JSON schema, the engine catalog and the composer workflow, each with a stable versioned identifier, a media type and a size.
A parameterized resource gives a short summary of a project opened in a session, addressed only by opaque session and project
ids. Nothing is read from disk to serve a resource beyond what the session already opened; no path is ever accepted or returned.

**Why this priority**: Exposing the guide, catalog and workflow is the feature's scope.

**Independent Test**: List resources and templates; read each static resource and compare it with the library's content (MGL
reference text, schema text, generator catalog); read a project summary through the template; read an unknown or path-like URI and
get the protocol's "resource not found" error.

**Acceptance Scenarios**:

1. **Given** a host, **When** it lists resources, **Then** it sees the guide, schema, engine catalog and workflow with versioned
   identifiers and media types, the same list on every call.
2. **Given** a resource identifier, **When** it is read, **Then** the content equals the library's content for that version.
3. **Given** a session with an opened project, **When** its summary resource is read, **Then** title, parts, sections and
   revision are returned; an unknown, closed or other-session id is "not found".
4. **Given** a `file:` URI, a path or a URL, **Then** "not found"; nothing is read.

---

### User Story 2 - Prompt templates with safe arguments (Priority: P1)

A host that supports MCP prompts lists original prompt templates (compose with MidiGenesis, review a candidate, learn MGL) and
gets one with arguments. User-supplied argument text is bounded, validated and placed inside clearly delimited data blocks that
the template tells the model to treat as data; the text cannot close the block, cannot add instructions outside it and cannot
change the server's rules (no prompt grants permissions or asks the model to apply changes to the user's project).

**Why this priority**: "Prompt injection boundaries" is half of the acceptance.

**Independent Test**: Get each prompt; pass argument text that tries to close the data block and issue instructions; check it
appears only escaped inside the block, the block markers appear exactly once each, and the fixed instructions are unchanged;
missing required, unknown or oversized arguments and unknown prompt names are protocol errors.

**Acceptance Scenarios**:

1. **Given** a goal with an injected closing marker and instructions, **Then** the closing marker appears once (the real one) and
   the injected text is escaped data inside the block.
2. **Given** a missing required argument, an unknown argument or an argument over its limit, **Then** a parameter error.
3. **Given** any prompt, **Then** its fixed text never tells the model to change files, grant itself permissions or apply
   candidates to the project.

---

### User Story 3 - Host capability detection (Priority: P2)

Hosts differ: some support resources and prompts, some only tools. The server announces exactly what it supports in both protocol
eras (resources without subscriptions or change notifications, prompts without change notifications); hosts that do not use
resources or prompts can read the same reference material through a read-only tool. Methods the server does not support
(subscriptions) are refused cleanly.

**Independent Test**: Discovery (modern) and initialization (legacy) announce `resources` and `prompts` with the supported
features; resource and prompt methods work in both eras; legacy `resources/subscribe` and modern `subscriptions/listen` are
"method not found"; the tool returns the same content as the resource.

**Acceptance Scenarios**:

1. **Given** a modern host, **Then** discovery lists the resources and prompts capabilities and results carry caching hints.
2. **Given** a legacy host after initialization, **Then** the same methods work without modern-only fields.
3. **Given** a tools-only host, **When** it calls the guide tool, **Then** it gets the same text as the resource.

### Edge Cases

- Cursor values: only the first page exists; any non-empty cursor is a parameter error.
- Resource reads honour permissions: static material needs catalog reading; project summaries need score reading (and the
  session's restriction).
- Very long argument values (above their limit) and control characters are refused, not truncated.
- Requests before legacy initialization without modern metadata keep the existing rule (parameter error).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The server MUST implement `resources/list`, `resources/templates/list` and `resources/read` for the versioned MGL
  guide, MGL schema, engine catalog and composer workflow, plus a project summary template by opaque ids, in both supported
  protocol revisions.
- **FR-002**: The server MUST implement `prompts/list` and `prompts/get` with original templates whose arguments are bounded,
  validated and escaped inside delimited data blocks.
- **FR-003**: Unknown resources and prompts, unknown or missing arguments and bad cursors MUST be parameter errors; no resource
  identifier may name a file, path or URL.
- **FR-004**: Capabilities MUST be announced in discovery and initialization; unsupported subscription methods MUST be refused.
- **FR-005**: The same static reference material MUST be readable through a read-only tool for hosts without resources support.
- **FR-006**: Resource reads MUST honour MG-196 grants and session restrictions.

### Key Entities

- **Resource**: uri (`midigenesis://...`), name, title, description, mimeType, size, version.
- **Resource template**: uriTemplate with session and project id parameters.
- **Prompt**: name, title, description, arguments (name, description, required, limit).
- **Prompt message**: role user, text with data blocks; optional embedded resource.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of listed resources read back with content equal to the library's content for their version.
- **SC-002**: 100% of injection attempts in prompt arguments stay inside their data block (markers counted exactly once).
- **SC-003**: Both protocol revisions announce and serve resources and prompts; unsupported methods are refused in 100% of cases.
- **SC-004**: Existing tests stay green in Debug, Release and core-only builds; existing tool entries stay byte-identical.

## Non-goals

- No subscriptions or change notifications, no completion API, no file or web resources, no user-authored prompts, no sampling
  or elicitation requests from the server.

## Assumptions

- `mgl::modelReference()`, `mgl::mglSchemaText()` and the generator registry are reused unchanged; MG-185 sessions and MG-196
  permissions are reused.
