# Feature Specification: Interface index with unsupported list (MG-3694)

**Feature Branch**: `feat/mg-3694-interface-index`

**Created**: 2026-12-18

**Status**: Draft

**Input**: Codex final handoff action 14 (N-b): one machine-readable list of the product's public interfaces, each with
its owner, its spec and whether it is supported, and a check that keeps the list true.

## Clarifications

### Session 2026-12-18

Autonomous run (lead standing rule): each question took the recommended default; all are reversible lead decisions.

- Q: Which test list holds the new checks, so the gate runs them? → A: MG_GATE_GOVERNANCE in tests/gate_scope.cmake
  (product guards, like governance.r6_studio_action_audit); gate.cmake is not touched.
- Q: When does a spec code span "name" an interface? → A: the span text equals the name, or starts with the name
  followed by a space; for commands the name is tried with its program prefix (`midigenesis X`, `midigenesis_ws X`,
  `midigenesis_ws studio X`, `studio X`) and bare. Substrings inside longer words never match.
- Q: What is the name of an `mcp-route` row? → A: the parity map's CLI command text (for example `midigenesis
  chart-replace`); its owner is resolved like a command and its reason is the parity note.
- Q: How are matcher modes listed so that a new mode cannot be missed? → A: the check enumerates the mg.match/1 modes
  from the matcher registry itself (each mode must map back to itself through the registry); a mode added to the
  registry appears as `INDEX missing matcher <mode>` and a removed one as `INDEX extra matcher <mode>` until the index is
  regenerated.
- Q: How long may the check take? → A: under 60 seconds on the development machine (CTest timeout 300 s); the spec
  search reads each spec.md once.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Find who owns an interface (Priority: P1)

A reviewer (engineering, research or the PM) sees a command, MCP tool, studio action, schema id, matcher mode, sidecar,
binding or trace format named in a run record or a handoff and needs its owning MG id and spec folder without searching
the repository.

**Why this priority**: AC-1. Every later review of a gated binary starts from "which feature owns this interface".

**Independent Test**: open the committed index and look up `chart-morph`, `chart.morph`, `mg.match/1` and
`action:actionAbout`; each row names a kind, an owning MG id that is in the ledger and a spec path.

**Acceptance Scenarios**:

1. **Given** the committed index, **When** a reviewer looks up any CLI command, MCP tool, studio action or dialog,
   schema id, matcher mode, sidecar, binding or trace format the product registers, **Then** exactly one row names it
   with its kind, owning MG id, spec path and support state.
2. **Given** a row, **When** the reviewer reads `owner_source`, **Then** it says how the owner was found (the registry
   record, the ownership map, the defining source file's header or the earliest spec naming it).

---

### User Story 2 - The index cannot drift (Priority: P1)

A developer adds a command, a tool or a schema version, or removes one, and forgets the index. The governance check
fails and names the interface.

**Why this priority**: AC-2. A stale index is worse than none.

**Independent Test**: planted inputs: one registered interface missing from the committed index fails with `INDEX
missing`; one index row naming nothing registered fails with `INDEX extra`; a changed owner fails with `INDEX changed`;
an ownership-map entry naming nothing registered fails with `MAP unknown`; an interface with no resolvable owner fails
with `OWNER unresolved`.

**Acceptance Scenarios**:

1. **Given** a registered interface that the committed index lacks, **When** the check runs, **Then** it exits non-zero
   and prints `INDEX missing <kind> <name>`.
2. **Given** an index row whose interface no registry holds, **When** the check runs, **Then** it exits non-zero and
   prints `INDEX extra <kind> <name>`.
3. **Given** the committed index equals the regenerated one, **When** the check runs, **Then** it exits 0 and prints
   one summary line with the counts per kind and `0 defects`.

---

### User Story 3 - See what is not supported (Priority: P2)

A reviewer needs to know which interfaces exist but are not supported for new work (read only, refused, or with no
route by design) before relying on them.

**Why this priority**: AC-3.

**Independent Test**: the committed index lists `mg.memory.event/1` as `read-only` with a reason, and the chart parity
rows that are CLI-only by design carry `unsupported` for their MCP route with the parity note as reason.

**Acceptance Scenarios**:

1. **Given** an interface the ownership map lists as read-only or unsupported, **When** the index is generated,
   **Then** its row carries that support state and the map's reason.
2. **Given** a chart CLI/MCP parity row with status `cli-only`, **When** the index is generated, **Then** an
   `mcp-route` row for that command is listed as `unsupported` with the parity note as reason.

### Edge Cases

- A schema id appears in several source files: one row; its owner comes from the first defining file (headers under
  include/ before src/, then path order).
- A name appears in two registries of the same kind (a legacy command and a studio command with the same words): they
  are different kinds (`cli` with program `midigenesis`/`midigenesis_ws`, `studio`), so two rows.
- An MCP tool is in both the main registry and the parity map: one `mcp` row; the parity map's review stdio tools not in
  the main registry get their own rows with server `review-stdio`.
- An owner MG id is not in the ledger, or its spec path is missing: defect `OWNER unknown`.
- The committed index is missing or not valid JSON: every registered interface is `INDEX missing`.
- Spec folders retired later (decision 97): the earliest-spec owner can move; the check then reports `INDEX changed` and
  the index is regenerated in the same commit.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The index is one generated JSON file, `tests/resources/generated/reference/interfaces/interface-index.json`
  (schema `mg.interface.index/1`), with rows sorted by kind, then program, then name (byte order); it is never edited by hand.
- **FR-002**: Rows come only from existing registries: the committed studio action audit (legacy `midigenesis` and
  `midigenesis_ws` commands, IA actions and dialogs, MCP tools), the CLI-GUI parity map (studio commands), the chart
  CLI/MCP parity map (review stdio tools and CLI-only routes, captured from the program that holds it), the matcher
  registry (mg.match/1 modes) and the schema-id string literals `"mg.<name>/<n>"` in src/ and include/.
- **FR-003**: Kinds are `cli`, `studio`, `mcp`, `mcp-route`, `ia`, `schema`, `matcher`, `sidecar`, `binding` and
  `trace`; a schema id is classified as sidecar, binding or trace by the ownership map's family prefixes, otherwise
  `schema`.
- **FR-004**: Every row has `owner` (an MG id in the ledger), `spec_path` (the ledger's spec path for that id, or its
  existing `specs/NNN-mg-XXX-*` folder), `owner_source` and `support` (`supported`, `read-only` or `unsupported`) with a
  `reason` when not supported.
- **FR-005**: Owner resolution order: the ownership map; the registry's own owner field (the IA catalogue's feature);
  for schema-family rows the first MG id in the header comment (first 400 bytes) of the defining source file, then the
  earliest spec; for command and tool rows the earliest spec folder (by number) whose spec.md has a code span equal to
  or starting with the interface name (with or without its program prefix), then the implementing file's header (studio
  commands, from the parity map).
- **FR-006**: The ownership map (`tests/governance/interface_index/map.json`, hand-edited) holds owner overrides,
  schema family prefixes and read-only/unsupported entries with reasons; every entry must name a registered interface.
- **FR-007**: Check mode regenerates the index in memory and prints one line per defect: `INDEX missing|extra|changed
  <kind> <name>`, `OWNER unresolved|unknown <kind> <name>`, `MAP unknown <name>`; then the summary line
  `interface index: <N> rows (<kind>=<n> ...), <D> defects`. Exit 0 with no defects, 1 with defects, 2 on an input error.
- **FR-008**: Write mode rewrites the committed index and then checks it.
- **FR-009**: CTest `governance.interface_index` runs the check on the live tree; `governance.interface_index_selftest`
  runs planted cases (missing, extra, changed, unresolved owner, unknown map entry, unsupported row) and passes only
  when each is detected.
- **FR-010**: The check reads files only, opens no connection and links no Qt; its driver starts only local programs
  of the build (the parity-map capture). It never walks .git, build, out, .claude or any path whose name contains
  `holdout`, and reads no private Music data. A missing or unreadable input (other than the committed index) is an input
  error (exit 2). gate.cmake is not changed.

### Key Entities

- **Index row**: kind, name, program or server (when the kind has one), owner, spec_path, owner_source, support,
  reason, registry (which input it came from).
- **Ownership map**: owners (name to MG id), families (schema prefix to kind), support (name to state and reason).

## Success Criteria *(mandatory)*

- **SC-001**: 100% of registered interfaces of the ten kinds appear exactly once in the committed index, each with an
  owner that is in the ledger and a spec path.
- **SC-002**: Each of the six planted defects is detected by the self-test (6 of 6), and the live check reports 0
  defects on the branch tip, in under 60 seconds.
- **SC-003**: The number of counted documents does not change (the index is JSON).
- **SC-004**: At least one read-only schema version and every CLI-only chart route appear as not supported with a reason.

## Assumptions

- The studio action audit and the CLI-GUI parity map are already kept current against the live programs by their own
  checks (governance.r6_studio_action_audit, governance.r6_cli_parity), so reading their committed files is reading the
  registries.
- Schema ids written only by Python experiment scripts are not product interfaces and are out of scope.
- Matcher modes are those of the mg.match/1 registry (identity, edit-2tick, hook-legacy-ppq8 at version 1).
- "Supported" means the product reads and writes it for new work; "read-only" means read for old records but never
  written; "unsupported" means it exists but is refused or has no route by design.
- Owner derivation is deterministic; the map corrects it where the derived owner is wrong or missing.
