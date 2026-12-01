# Feature Specification: MG-361 Role context

**Feature Branch**: `361-mg-361-role-context`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-361 Role context: Build bounded context from durable snapshot, relevant motifs, selected bars and locks; include a curated per-role set of read, analyze and propose MCP musical tools (at most 20 strict tools) offered to Claude and local Qwen through the provider factory tool loop. Acceptance: exact scope, minimized payload and stable references; per-role tool set recorded and bounded; no write-to-main, shell, network, file or code tools." This feature implements the owner amendment of 2026-12-01 in autocreator.md section 6.

**Dependency**: This feature depends on MG-360 (task assignment, which provides each task's base revision and scope) and MG-359 (durable sessions). It also uses these features that are on main: MG-174 (strict client tool loop), MG-183 (MCP tool registry), MG-331 (song-workspace MCP tools), MG-220 (context compression), and MG-482..489 (provider factory, consent, minimization and isolation).

## Clarifications

### Session 2026-11-30

I resolved these questions on my own with documented defaults that can be reversed. None of them is an owner approval.

- Q: Which tool registry counts as "the registry" for in-app roles? → A: The built-in registry plus the MG-331 song-workspace tools. That is the registry an MCP host gets when it binds a song workspace. The file-workspace tools (projects opened from disk roots) are excluded, because in-app tasks work on the durable workspace.
- Q: How are optional tool parameters handled under the provider limits? → A: Each tool entry lists the optional parameters it offers. Unlisted optional parameters are left out of the offered schema and take the tool's own defaults. With at most 12 tools and the limits checked at validation, a role's request always fits.
- Q: Does a role without a provider get tools? → A: No. Offline-only roles (the reviewer, the coordinator and the revision specialist) get an empty tool set. A task routed offline also gets no tools, because tools are offered only through a provider's tool loop.
- Q: Where is the staged proposal recorded? → A: The bridge returns it in the run result. The caller attaches it to the task (MG-362+). The candidate itself is already durable on its own draft branch through MG-331/329. In this feature, the proposal list and the unchanged main head are the evidence.
- Q: What does "recorded" mean for the tool set? → A: Each built context appends a `task.context` event to the task. The event records the hash, bytes, estimated tokens, base revision, tool-set version and tool names. Prompts and context text are never stored.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each role sees exactly its part of the song (Priority: P1)

When a role task runs, such as the bass part of the chorus, the role receives a compact view of the song version the task was assigned to (its base revision):

- the bars and tracks in the task's scope, with every note and its stable id
- the motifs the role needs
- every lock in the song (locked tracks, notes, chords and sections)
- the song constraints and the task's own constraints
- stable references (revision id and token, section labels, track names)

The view stays within a byte budget. It contains no title, no file paths and no secrets. It is built from the durable workspace, never from an earlier conversation (autocreator.md section 6).

**Why this priority**: The acceptance criterion requires exact scope, a minimized payload and stable references. Every provider request is built from this view.

**Independent Test**: Build the context for a task scoped to bars 5..12 of one track on a known song. The context lists exactly the notes of that track that start in bars 5..12, with their ids. It lists every lock and both kinds of constraint, names the base revision, and stays within the budget. Building it twice gives the same bytes. A song with a path-like or key-like string in its title still yields a context without that string.

**Acceptance Scenarios**:

1. **Given** a task assigned to bars 5..12 and the track "Bass", **When** its context is built, **Then** the selected notes are exactly the "Bass" notes whose start lies in bars 5..12. Each carries its stable id and lock flag, and no other track's notes appear in full.
2. **Given** a locked note outside the scope, **When** the context is built, **Then** the lock still appears in the lock summary, because locks are never dropped.
3. **Given** a budget too small to hold the references and locks, **When** the context is built, **Then** it is refused, not truncated.

---

### User Story 2 - Each role gets a small, curated, safe toolset (Priority: P1)

A role that may consult Claude or a local Qwen model is offered a small, role-specific set of MidiGenesis musical tools. Examples are reading the current song, a harmony progression generator for the harmony role, and drum and fill generators for the rhythm role. The set is not the whole registry, because every tool definition costs tokens on each request, and long tool lists lower the accuracy of tool selection, especially for a local 27B model (sources S580, S581, S584, S586).

Each listed tool is either a read tool, an analyze tool or a propose tool. Write-to-main, shell, network, file, code and export tools are never offered. Offline-only roles get no tools. Only roles whose contract proposes changes get the propose tool.

**Why this priority**: This is the owner amendment. The tool set must be recorded and bounded.

**Independent Test**: For each of the 20 roles, validate its tool set against the in-app registry:

- Every name exists in the registry.
- Every tool is classified read, analyze or propose.
- No tool has an excluded side effect or capability.
- The offered strict definitions fit the provider limits: at most 20 strict tools, 24 optional parameters and 16 union-typed parameters per request (S582).

**Acceptance Scenarios**:

1. **Given** the reviewer or the coordinator (offline-only), **When** its tool set is requested, **Then** it is empty.
2. **Given** a set that lists an export tool, a project-mutation tool or an unknown name, **When** it is validated, **Then** validation fails and names the tool.
3. **Given** any role, **When** its tools are offered, **Then** the input schemas contain no identity, path, session or database fields. The bridge supplies those, so the model cannot choose them.

---

### User Story 3 - A tool-produced change is only ever a staged proposal (Priority: P1)

If a model calls a propose tool, the change is stored as a candidate on a separate draft branch. It is recorded for the task as a staged proposal awaiting the user. The accepted main branch never changes.

**Why this priority**: The amendment requires that "tool-produced changes are staged proposals only (never writes to accepted main)".

**Independent Test**: Run the client tool loop with a scripted mock provider. The provider reads the song, then proposes a changed score through the propose tool. After the run:

- the main branch head and token are unchanged
- the candidate exists on a draft branch, authored by an agent
- the staged-proposal list contains exactly that candidate

A scripted call to a tool that was not offered (for example an export tool) is refused by the loop, and its handler never runs.

**Acceptance Scenarios**:

1. **Given** a proposing role, **When** the mock model calls the propose tool with a changed score, **Then** one staged proposal is recorded and main is unchanged.
2. **Given** a non-proposing role (for example the independent critic), **When** a mock model tries to call the propose tool, **Then** the loop refuses it as an unknown tool, because it was never offered.

---

### User Story 4 - What was offered is recorded (Priority: P2)

For every context built for a task, the session records:

- the context hash
- its size in bytes and its estimated tokens
- the base revision
- the tool-set version and the exact tool names offered

This lets later reviews and the plan-only versus tool-use comparison (MG-375) see what each request contained. Prompts and responses are not stored.

**Why this priority**: The tool set must be "recorded and bounded", and provenance depends on this record.

**Independent Test**: Record a context for a task, then reload the session. The recorded entry matches the built context's hash, byte count, tool-set version and tool names, and holds no prompt or context text.

### Edge Cases

- A role whose provider profile is `offline` gets a context but no tools.
- A task without a base revision snapshot (the revision is missing) is refused (`orch.ctx.base`).
- If a role's tool set would exceed the provider's strict limits after projection, it is refused when the tool set is validated, not at request time.
- If the model passes extra fields, the input is refused by schema validation inside the registry. The bridge also removes identity, path and session fields before calling.
- The propose tool requires a current read token. A stale token is refused by the song workspace (MG-331), and the refusal is returned to the model as a tool error.
- A huge tool result is clipped by the loop (MG-174). Clipping never hides the error status.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST build a role context from the task's base revision, as stored in the workspace. The context MUST contain:
  - the task (key, kind, role)
  - the scope (region and tracks)
  - the selected notes (tracks in scope, bars in scope, stable ids, lock flags; bounded)
  - the role's compressed song summary, including motifs, sections and locks (MG-220)
  - the song constraints and the task constraints
  - stable references: revision id, revision token and content revision
- **FR-002**: The context MUST respect a byte budget of 1024..65536 bytes, default 8192. References and locks MUST never be dropped: if they cannot fit, the build is refused (`orch.ctx.budget_too_small`). Building the same input MUST produce identical bytes.
- **FR-003**: The context MUST pass the existing minimization check (MG-179/MG-488): no path-like or secret-like text and no song title. A violation is refused (`orch.ctx.minimization`).
- **FR-004**: There MUST be a versioned per-role tool-set table (version 1) covering all 20 roles. Each entry lists tool names and, for each tool, the optional parameters it offers. Offline-only roles MUST have empty sets. Propose tools MUST appear only for roles whose contract proposes changes. Each set MUST have at most 12 tools, which keeps it well under 20.
- **FR-005**: Tools MUST be classified from the registry's metadata:
  - **read**: read-only, with the `score.read` capability
  - **analyze**: read-only, with the `catalog.read` or `mgl.read` capability
  - **propose**: candidate-write, with only the `candidate.write` capability

  The candidate must be stored on a draft branch. Any tool with a project-mutation or export side effect, a forbidden capability, a forbidden name token, or an input that requires a file-workspace session or project id MUST be inadmissible.
- **FR-006**: Validation MUST check every role's set against the in-app registry, which is the built-in tools plus the song-workspace tools. It MUST check that names exist, classes are admissible, provider names are unique, and the strict limits hold after projection: at most 20 strict tools, at most 24 optional parameters and at most 16 union-typed parameters per role request. Validation MUST report every problem.
- **FR-007**: The bridge MUST offer each tool as a strict client tool. The bridge works as follows:
  - **Name mapping**: dots in a tool name are mapped to underscores.
  - **Schema projection**: the projected schema keeps the required properties plus the listed optional ones. It drops keywords the provider does not support. It sets `additionalProperties: false` on every object.
  - **Handler**: the handler validates the input against the registry's full schema and calls the registry with a tool context bound to the song workspace.
- **FR-008**: A propose call's successful result MUST be recorded as a staged proposal (tool, candidate revision, branch, hash, base token). The bridge MUST verify that the main branch head is unchanged after every tool call. If main changed, the run fails (`mcp.roletools.main_changed`).
- **FR-009**: Recording a context MUST append a `task.context` event to the task's history. The event holds the hash, bytes, estimated tokens, base revision, tool-set version and tool names. It never holds context text, prompts or responses.
- **FR-010**: Nothing in this feature MUST send to a real provider. Tests use scripted mocks only, and the benefit of tools is not claimed (MG-375 measures it).

### Key Entities

- **RoleToolSet**: role, version, entries (tool name, optional parameters offered).
- **RoleContext**: JSON, compact text, bytes, estimated tokens, hash, base revision, tool names, tool-set version.
- **StagedProposal**: tool, candidate revision, candidate branch, candidate hash, base token.
- **ContextRecord** (`task.context` event): hash, bytes, estimated tokens, base revision, tool-set version, tools.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a fixture song, the context's selected notes equal exactly the notes expected by an independent filter (track and bar range), 100% of locks are present, and two builds are byte-identical.
- **SC-002**: All 20 role tool sets validate. Each has at most 12 tools, and each fits within 20 strict tools, 24 optional parameters and 16 union-typed parameters. Every injected bad entry (unknown, export, mutation, file-workspace tool) is reported.
- **SC-003**: In the mock tool-loop run, the main head is unchanged, exactly 1 staged proposal is recorded, and a non-offered tool call executes 0 handlers.
- **SC-004**: The recorded context entry matches the built context and contains 0 bytes of context text.
- **SC-005**: The core context builder and the tool-set data build and run in the Qt-free core preset.

## Assumptions

- The in-app registry is the built-in registry plus the MG-331 song-workspace tools. The file-workspace tools (`score.*`, `evaluate.*`, `*.apply`, `candidate.*`) need a stdio MCP session over project files, so they are not admissible for in-app tasks.
- The propose class contains `song.propose`, which stores candidates on a draft branch. Analysis tools that need a file-workspace project stay out of scope until a song-workspace equivalent exists.
- The tool sets are a documented starting point. Their benefit is a hypothesis until MG-375 measures it. No listening or real-model claim is made.
- Consent, budget, audit and isolation are applied by the existing provider factory chain around the provider passed to the tool loop (MG-482..489). This feature does not construct providers.
