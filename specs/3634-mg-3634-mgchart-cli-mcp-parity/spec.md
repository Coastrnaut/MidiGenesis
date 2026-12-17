# Feature Specification: MG-3634 · MGChart CLI and MCP parity (F25)

**Feature Branch**: `speckit/f-surfaces` (built on main before this spec; gate 20261217T051341Z, source 4e3baefae)

**Created**: 2026-12-17

**Status**: Draft (specifies the feature as built and gated)

**Input**: Owner decision 115, 2026-12-16, programme row F25: "Check src/cli/main.cpp, src/mcp/tools, morph_stdio.py,
tool schemas and action audit. Keep server-owned paths and inline client data separate. Version breaking changes."
Acceptance (ledger): parity tests cover every command and refusal. F25 text: compare normalized CLI and MCP outcomes,
cancellation, size limits and invalid requests; reject client filesystem injection; refresh tool inventory, glossary and
Studio audit tests. Predecessors: MG-3618 (F11), MG-3632 (F23), MG-3633 (F24).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (the feature is built and gated; CLAUDE.md autonomy rule).

- Q: What does "normalized outcome" mean when comparing the CLI with a tool? → A: JSON results compared after parsing (a JSON round trip, key order and whitespace ignored); MIDI compared by SHA-256 of the bytes; refusals compared by code, or by text where the CLI prints no code.
- Q: Which tools must the client path injection check cover? → A: every chart tool that takes chart text inline (`chart.extract`, `chart.export_midi`, `chart.check`, `chart.analyze`, `chart.format_preview`, `chart.morph`), with eight path-like field names (`path`, `file`, `out`, `base`, `dir`, `workspace`, `handoff_root`, `bin_dir`) at the top level, one nested field and one reference; `chart.identity_check`, `chart.from_score` and `chart.patch` take inline MIDI or an opaque project id and rely on their strict argument schemas.
- Q: What happens to the review stdio adapter row when Python is not available? → A: that one comparison is skipped and the native rows still run; the adapter's tool names are still checked against the map from the script text.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The same chart work gives the same answer from the CLI and from a model (Priority: P1)

A person runs a chart command (extract, write, morph, MIDI export, identity check, analyze, format, from-score, patch)
on the command line; a model calls the matching MCP tool with the same chart, notes and settings sent inline. Both get
the same result, or both get the same refusal.

**Why this priority**: the reviewer and the model must see one product. A silent difference between the two surfaces
would make a model's proposal unreproducible by the person.

**Independent Test**: `mcp.chart_cli_parity` runs the CLI on the funk-002 fixture, runs the same requests through the
native tool registry in process and compares the normalized outcomes.

**Acceptance Scenarios**:

1. **Given** the funk-002 fixture, **When** `chart-extract`, `chart-write`, `chart-morph` (catalogue and one change)
   and `midi-export` (with and without a credit) run on the CLI and `chart.extract`, `chart.write`, `chart.morph` and
   `chart.export_midi` run with the same data inline, **Then** the normalized results are equal (parsed JSON equal; MIDI SHA-256 equal).
2. **Given** an unknown section, **When** both sides run it, **Then** both refuse with the same refusal code (CLI exit 5).
3. **Given** broken chart text, **When** both sides export it, **Then** both refuse with the same text (CLI exit 4;
   tool `chart.export.invalid: <the CLI's message>`).
4. **Given** a write request that carries a field outside the contract (a file path), **When** both sides run it,
   **Then** both refuse it: the CLI with `chart.write.request` (exit 5), the tool at its argument schema with
   `mcp.tool.invalid_arguments` (a documented difference of refusal layer, not of outcome).

---

### User Story 2 - A model can never make the server read or write a path it chooses (Priority: P1)

**Why this priority**: client filesystem injection is a security boundary (constitution: offline, no file tools for
models).

**Independent Test**: the parity check sends every path-like field (top level and nested, in references too) to every
chart tool.

**Acceptance Scenarios**:

1. **Given** any chart tool that takes chart text inline, **When** a request carries a path field (the eight names of the clarification, at the top
   level, nested in a morph policy or inside a reference), **Then** the tool refuses it with `mcp.tool.invalid_arguments` and touches no file.
2. **Given** a path string where chart text belongs, **When** a tool reads it, **Then** it is parsed as chart text and
   refused as such; no file is opened.

---

### User Story 3 - Experiment runs answer the same status and cancel on both surfaces (Priority: P2)

A person names a run folder to `midigenesis experiment status|cancel|resume`; the model names the same run by its
opaque run id to `chart.experiment`. Both read the same run record, whether the run belongs to the review runner
(`experiment.json`, `result.json`) or to the lifecycle controller (`run.json`, MG-3629).

**Independent Test**: synthetic run workspaces in the parity work folder; no Python run is started for these rows.

**Acceptance Scenarios**:

1. **Given** a running review-runner workspace, **When** `experiment status` runs, **Then** it prints `result.json` as
   written; a queued one (no result yet) prints `{"run_id": ID, "stop": "queued"}`.
2. **Given** a running workspace, **When** `experiment cancel` runs, **Then** a cancel request is recorded; **Given** a
   finished one, **Then** it is refused with `monitor.cancel.not_running`.
3. **Given** a folder with no run, **When** status runs, **Then** `monitor.run.unknown`; **Given** resume with nothing
   to resume, **Then** `experiment.resume.nothing`.
4. **Given** a lifecycle controller workspace, **When** `experiment status|cancel` runs, **Then** the answers equal
   `midigenesis lifecycle status|cancel` (cancel file schema `mg.experiment.cancel/1`; a finished run is refused).
5. **Given** an `mg.experiment.controller/1` plan, **When** it is given to `midigenesis experiment`, to `midigenesis
   lifecycle run` and (when Python is available) to `chart.experiment` through the review stdio adapter, **Then** the
   decision, state and stop are equal.

---

### User Story 4 - Every command is accounted for in one versioned map (Priority: P2)

**Independent Test**: the parity check compares the map with the tool registry, the CLI usage text and the review
stdio adapter's tool list.

**Acceptance Scenarios**:

1. **Given** the map `mg.chart.cli_mcp_parity/1`, **When** a `chart.*` tool is registered or a chart command appears in
   the CLI usage without a row, **Then** the check fails naming it.
2. **Given** a CLI-only row (`chart-patch-profile`, `revisions`), **Then** it names no tool and states why.
3. **Given** the revision store CLI (`midigenesis revisions`), **When** it scans, shows, reads a pointer, takes and
   releases the title lease, promotes without the lease or rolls back without a pointer, **Then** reads succeed and the
   unauthorized moves are refused (`revision.lease`, `experiment.lease_held`).

### Edge Cases

- Chart text one byte over 262144 bytes is refused on both sides (CLI exit 3; tool `mcp.tool.invalid_arguments`);
  text at the cap is accepted.
- An expired tool time budget cancels a synchronous native tool with `mcp.tool.timeout` and no result.
- CLI output is compared as raw bytes; no console code page decoding.
- Running the stdio adapter row needs Python; without it that row is skipped and the native rows still run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One versioned parity map (`mg.chart.cli_mcp_parity/1`) lists every MGChart and experiment command pair:
  CLI form, tool, server (native or review stdio), CLI inputs, tool inputs, refusal family, cancellation model, status
  (`parity`, `cli-only`, `mcp-only`, `pending:MG-NNNN`) and the documented difference.
- **FR-002**: A row whose status leaves `parity`, a removed row or a changed refusal family is a breaking change: it
  needs a new schema version and an MG id.
- **FR-003**: The CLI reads and writes only files the person names; every MCP tool takes chart text, notes and
  reference MIDI inline, or an opaque server-owned id, and refuses any client path. Server-owned folders (the review
  adapter's `--handoff-root`, its `--bin-dir`) are set by the person who starts the server, never by a request; no
  request can name, widen or replace them.
- **FR-004**: `chart.export_midi` returns the same MIDI bytes as `midigenesis midi-export FILE.mgchart` (base64, at most
  180000 bytes), with the same credit handling.
- **FR-005**: Accepted requests give equal normalized results on both sides; refused requests give the same refusal
  code, or the same text where the CLI prints none. Where a tool refuses earlier at its argument schema
  (`mcp.tool.invalid_arguments`: unknown fields, path fields, over-size text) the difference is the refusal layer only:
  both sides refuse and neither produces a result.
- **FR-006**: Both sides enforce the 262144-byte chart text limit.
- **FR-007**: Native chart tools are synchronous and bounded by the tool time budget; experiment work is cancelled by
  status/cancel/resume actions over the run record.
- **FR-008**: `midigenesis experiment status|cancel|resume` reads the same run record as `chart.experiment`, through one
  shared Qt-free run monitor, for review-runner and lifecycle-controller workspaces; a finished run is never cancelled.
- **FR-009**: An `mg.experiment.controller/1` plan given to `midigenesis experiment` runs as `midigenesis lifecycle run`.
- **FR-010**: Two commands are CLI-only by design and their rows say why: `midigenesis revisions` (MG-3632 store; no
  MCP tool; pointer moves need the title lease) and `midigenesis chart-patch-profile` (MG-3618; prints a profile digest
  for the review package).
- **FR-011**: The tool inventory (generated tool catalogue, interop catalogue, MCP README), the free-text boundary list
  and the Studio audit coverage map list the new tool.
- **FR-012**: The parity test runs offline: no provider, no network.

### Key Entities

- **Parity row**: one CLI/tool pair with its path ownership, refusal family, cancellation model and status.
- **Run workspace**: a folder of one experiment run; review runner (`experiment.json`, `result.json`, `cancel`) or
  lifecycle controller (`plan.json`, `run.json`, `cancel`, `result.json`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of registered chart tools and CLI chart commands have a map row (zero unmapped).
- **SC-002**: Each of the four `midigenesis` chart-command pairs (extract, write, morph, MIDI export) has at least one
  accepted comparison, all equal; refusal comparisons exist for extract, write and export, all matching. The studio and
  identity rows are checked for map presence here; their behaviour is covered by their own feature tests
  (MG-3593, MG-3594, MG-3607).
- **SC-003**: Every chart tool that takes chart text inline refuses every client path field tried (zero accepted).
- **SC-004**: The size limit is exercised on both surfaces; the time budget cancellation on the tool surface; the
  experiment status, cancel and resume refusals on the CLI over both workspace kinds, and the controller plan on the
  CLI and (with Python) through the adapter.
- **SC-005**: `mcp.chart_cli_parity` passes in the product gate (it did in gate 20261217T051341Z).

## Assumptions

- Studio CLI chart commands (`midigenesis_ws studio chart ...`) are compared at their native tool rows; their own
  behaviour is covered by MG-3593/3594 tests.
- "Glossary" in F25 is read as the tool inventory documents above; no separate glossary entry is needed for a tool name.
- The Python review stdio adapter rows (`chart.review`, `chart.deliver`, `morph`, `morph.opportunities`,
  `chart.suggest`) are checked for presence in the adapter; their behaviour is covered by the review tests.
- Out of scope: new tools, a GUI, provider calls.
