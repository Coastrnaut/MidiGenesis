# Feature Specification: MG-577 Developer architecture guide

**Feature Branch**: `577-mg-577-developer-architecture-guide`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-577 Developer architecture guide: Describe workspace service, command bus, state graph, render backends and extension contracts. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: ADR links and dependency tests; no competing authority. Preserve existing functionality and approved Round 3 decisions."

## Divergence note

MG-577 names MG-576 as its predecessor (done in this branch, not yet recorded); the formal chain runs through MG-571,
not recorded. The guide documents main as implemented; it adds no ADR and changes no dependency rule. It links the
existing ADRs (docs/architecture/adr 0001..0008 and docs/round3/adr 0001), the boundaries page and the edit-path
inventory instead of restating them.

## Clarifications

### Session 2026-12-01

Resolved autonomously with documented, reversible defaults; no owner blocker.

- Q: What does "command bus" mean in this codebase? → A: Two existing dispatch layers: the shared workspace command contract (`include/midigenesis/workspace/commands.h`, JSON requests for the CLI, studio and MCP host) and the studio command dispatcher (`include/midigenesis/shell/commands.h`). No new bus is invented.
- Q: What does "state graph" cover? → A: The revision graph (versions and branches), the task DAG with the session lifecycle, and the coordinator's staging state; the guide says which is persisted and which is derived.
- Q: How does the checker match the dependency-rules table? → A: Table `## Dependency rules` with header Rule | Kind | ADR | What it forbids; the set of Rule cells must equal the rule ids in dependency-rules.json; Kind must be include, link or construct; ADR must be the rule's ADR stem's number.
- Q: How is ADR completeness checked? → A: Table `## ADR index` with header ADR | Decision; every file in docs/architecture/adr and docs/round3/adr must be linked from it.
- Q: How is "no competing authority" demonstrated? → A: The guide links the edit-path inventory, names the construct rules `workspace-writes-service-only` and `workspace-open-hosts-only`, and labels legacy paths as legacy; the checker requires these names and the two enforcing CTests.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new contributor finds the one place that changes a song (Priority: P1)

A developer adding a feature that modifies music needs to know the single authority (workspace service), its commit
path, the writer queue and the read models, and which checks will fail if they bypass it.

**Why this priority**: Acceptance requires "no competing authority".

**Independent Test**: The workspace-service section names the service, its compare-and-commit rule, the writer queue
and read models with source facts, links the edit-path inventory and names the two architecture rules that enforce
the single authority.

**Acceptance Scenarios**:

1. **Given** the guide, **When** a developer asks how to change a song, **Then** it says: through `WorkspaceService`
   (directly, through the shared command contract, or a bridge), never by writing store records.
2. **Given** the guide, **When** the developer looks for enforcement, **Then** it names `workspace-writes-service-only`,
   `workspace-open-hosts-only` and `scripts/edit_paths_check.py`.

---

### User Story 2 - A developer respects the layer rules (Priority: P1)

**Why this priority**: Acceptance requires dependency tests and ADR links.

**Independent Test**: A dependency-rules table lists every rule of `docs/architecture/dependency-rules.json` with its
kind and ADR; the checker fails when the guide misses a rule, names an unknown rule or pairs a rule with the wrong ADR.

**Acceptance Scenarios**:

1. **Given** the rules file gains a rule, **When** the guide is not updated, **Then** the guide checker fails.
2. **Given** the guide, **When** the reader asks whether the core may use Qt, **Then** it cites `core-no-qt`,
   `core-links-no-qt`, the core-only preset and ADR 0001.

---

### User Story 3 - A developer understands commands, state graphs and rendering (Priority: P2)

**Independent Test**: Sections for the command bus (shared workspace command contract and studio command dispatcher),
state graphs (revision graph, task DAG and session lifecycle, coordinator staging state) and render backends (draw
list, raster and accelerated backends, backend selection, render cache, async jobs) each have source facts.

**Acceptance Scenarios**:

1. **Given** the command section, **When** the reader asks who the caller is, **Then** the guide states the host binds
   the actor; request fields cannot claim it.
2. **Given** the render section, **When** acceleration fails, **Then** the guide states the software path remains and
   hit testing never depends on the path.

---

### User Story 4 - An extension author knows the contracts (Priority: P2)

**Independent Test**: The extension section covers MCP tool registry and capabilities, curated role tools, song
workspace tools, provider adapters (factory only), and worker extensions in a sandbox, each with facts.

**Acceptance Scenarios**:

1. **Given** the guide, **When** an author wants a new provider adapter, **Then** it states only the factory may
   construct adapters (`provider-adapter-factory-only`, ADR 0007).

### Edge Cases

- The ADR index must list every ADR file present; a new ADR without an index entry fails the checker.
- Round 3 ADR numbering (R3-0001) differs from the architecture ADRs; both are resolved.
- Legacy paths (CLI `.mgproj`, in-memory MCP sessions, the in-memory composer panel) are named as legacy, not as
  competing authorities of a workspace song.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST describe the workspace service, store port, writer queue, read models and the commit
  path, and state that it is the single authority for workspace songs.
- **FR-002**: The guide MUST describe the command bus: the shared workspace command contract (commands, host-bound
  actor, error codes) and the studio command dispatcher (one command per identifier, refusal order).
- **FR-003**: The guide MUST describe the state graphs: revision graph, task DAG and session lifecycle, coordinator
  staging state, and how they are persisted or derived.
- **FR-004**: The guide MUST describe render backends: backend-neutral draw list, raster and accelerated backends,
  backend selection and fallback, render cache, async jobs and thread roles.
- **FR-005**: The guide MUST describe extension contracts: MCP tool registry, curated role tools, song workspace
  tools, provider adapters and the factory, worker extensions and the sandbox.
- **FR-006**: The guide MUST contain a dependency-rules table covering exactly the rules of
  `docs/architecture/dependency-rules.json` with their kind and ADR; the checker MUST verify completeness and ADR
  pairing, and that `core-no-qt` and `core-links-no-qt` are present.
- **FR-007**: The guide MUST contain an ADR index listing every ADR file in `docs/architecture/adr/` and
  `docs/round3/adr/` with a resolving link; the checker MUST verify completeness.
- **FR-008**: The guide MUST name the enforcing tests (`governance.architecture`, `governance.edit_paths`, the
  core-only preset) and link the edit-path inventory and boundaries page.
- **FR-009**: Every source fact MUST resolve; negative self-test per rule class.
- **FR-010**: The guide MUST NOT describe any second writer of workspace songs as authoritative.

### Non-functional requirements

- **NFR-001**: Offline standard-library checks; no product code change; no new rule or ADR.

### Non-goals

- No refactoring, no new ADR, no new dependency rule.

### Error states the guide must explain

`ws.service.stale`, `ws.queue.full`, `ws.command.unknown`, `factory.consent_missing`, `jobs.queue.full`.

### Key Entities

- **Guide**: `docs/guides/developer-architecture.md`.
- **Dependency rule row**: Rule | Kind | ADR | What it forbids.
- **ADR index row**: ADR | Decision (link).

## Success Criteria *(mandatory)*

- **SC-001**: Checker 0 defects; all facts resolve.
- **SC-002**: 100% of dependency rules and 100% of ADR files appear in the guide.
- **SC-003**: `governance.architecture` and `governance.edit_paths` pass unchanged.
- **SC-004**: Self-test detects every seeded defect class including dependency and ADR-index classes.

## Assumptions

- `docs/guides/` is the location (checked by docs_check links too). No external sources; S960..S969 unused.
