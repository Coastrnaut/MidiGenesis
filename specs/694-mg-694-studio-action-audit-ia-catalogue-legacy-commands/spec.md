# Feature Specification: Studio action audit: IA catalogue, legacy commands and experiment instruments

**Feature Branch**: `feat/mg-690-branch-commands` (slot-2 group branch: MG-690, MG-686, MG-689, MG-670, MG-694)

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-694 (R6-206) Studio action audit: IA catalogue, legacy commands and experiment instruments. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C20-R2, C11-R1 (inventory.md; moves no claim reason). Who: the engineering lead, feature agents and the research lead. What must be true when done: Behaviour: the coverage of studio actions by the CLI is an enumerated, regenerated record rather than an assertion (C20-R2). Basis: Memon, Banerjee and Nagarajan 2003, doi:10.1109/WCRE.2003.1287256 (enumerate a GUI's actions automatically). Acceptance scenarios: Every IA action and dialog and every legacy command has a row; experiment-used non-studio commands appear as violations (expected 0 once the instrument features are merged); the audit is regenerated, never hand-edited; tests named here pass. Failure that must be detectable: An IA item, legacy command or experiment-used command has no row, or a violation is hidden. Any of these means not done."

## Clarifications

### Session 2026-12-05

- Q: Who writes the audit? → A: A generator from the IA catalogue, the catalog and the entries; an action with no
  studio command yet is listed as `planned: R6-NNN`, never dropped. The prompt named a `python -I` generator; the
  owner's rule (CLAUDE.md, 2026-12-04/05: tooling is C++ and CMake, Python only in `scripts/experiments/`) makes it a
  C++ `mg_repo_check` subcommand with a CMake driver (reversible lead decision). (FR-006; US1 sc. 1.)
- Q: Legacy `midigenesis` commands? → A: Listed with their studio equivalent or `legacy only`; they stay available,
  but no Round 6 experiment may use one. (FR-002, FR-004; Assumptions.)
- Q: Native code? → A: None in the product (no `src/` change, nothing links differently); docs plus governance checks
  only, the checks being tooling C++ and CMake. (FR-009.)
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD. (FR-009.)

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read which studio command covers each studio action (Priority: P1)

The engineering lead or the research lead opens the studio action audit and finds, for every action and dialog of the
studio's IA catalogue, the studio command that does the same headless, or the planned feature (`planned: R6-NNN`), or
the stated reason it has no command (for example a purely visual dialog).

**Why this priority**: C20-R2 says the studio's actions are scriptable; that is only checkable when the coverage is an
enumerated record.

**Independent Test**: regenerate the audit and compare it with the committed one; count the IA rows against the IA
catalogue.

**Acceptance Scenarios**:

1. **Given** the IA catalogue (`docs/lab/engineering/rounds/round4/ux/ia-catalogue.json`), **When** the audit is
   generated, **Then** it has exactly one row per item of kind `action` or `dialog` (70 and 63 at the time of writing;
   the counts are read from the file), each with its coverage: `studio: <command>`, `planned: R6-NNN` or
   `none: <reason>`.
2. **Given** a coverage that names a studio command, **When** the audit is generated, **Then** that command exists in
   the studio command catalog (`midigenesis_ws studio --help --json`); a name that does not exist is a defect.
3. **Given** an IA action or dialog without a coverage entry, **When** the audit is checked, **Then** the row is still
   written with coverage `unmapped` and the check fails naming the item.

---

### User Story 2 - See the legacy and MCP commands next to the studio commands (Priority: P1)

The lead sees every command of `midigenesis` (including the `mgl`, `judge` and `listen` subcommands), of
`midigenesis_ws` outside `studio`, and every MCP tool, each with its studio equivalent, `legacy only` or `mcp only`
and a reason.

**Why this priority**: the legacy commands stay available, but no Round 6 experiment may use one; the audit is where
that rule is visible.

**Independent Test**: the command lists are read from the programs' own `--help` output and the committed MCP tool
catalogue fixture; the audit has one row for each.

**Acceptance Scenarios**:

1. **Given** the usage lines printed by `midigenesis --help` and `midigenesis_ws --help`, **When** the audit is
   generated, **Then** every command they list (with `a|b|c` subcommand alternatives expanded) has one row.
2. **Given** the MCP tool list `tests/fixtures/mcp/interop/tools.catalog.txt`, **Then** every tool has one row.
3. **Given** a legacy or MCP command without a coverage entry, **Then** its row says `unmapped` and the check fails.

---

### User Story 3 - Find experiments that still use a non-studio command (Priority: P1)

The research lead sees every command named (in backticks) by a frozen Round 6 experiment entry
(`docs/lab/round6/experiments-r6.md`, `## Exx` sections), with the entry id: a studio command that exists, a studio
command that is planned (`planned: R6-NNN`), or a violation (a `midigenesis` or `midigenesis_ws` command outside
`studio`, or `midigenesis_mcp`).

**Why this priority**: experiments must drive the product through the studio CLI (theme T15); a hidden violation would
make a result depend on a legacy path.

**Acceptance Scenarios**:

1. **Given** an entry that names `` `midigenesis mgl compile` ``, **When** the audit is generated, **Then** a violation
   row lists the entry id and the command, and the violations count in the audit's summary counts it.
2. **Given** an entry that names a studio command that is not yet in the catalog, **When** a planned feature is
   recorded for it, **Then** the row says `planned: R6-NNN`; **when** none is recorded, the check fails naming the
   entry and the command.
3. **Given** the current frozen entries, **Then** the number of violations is reported (expected 0).

---

### User Story 4 - The audit is regenerated, never hand-edited (Priority: P2)

**Acceptance Scenarios**:

1. **Given** the committed audit (JSON and Markdown), **When** the governance check regenerates it from its inputs,
   **Then** any difference fails the check with the first differing line, and `--write` rewrites both files.
2. **Given** a Markdown audit whose violation rows were removed by hand, **Then** the check fails (a hidden violation).

### Edge Cases

- An IA item id that appears twice: one row, the check names the duplicate.
- A coverage entry for an id that no longer exists: the check fails naming the stale entry (the map stays honest).
- A help line that is not a usage line (`exit codes: ...`, continuation lines): ignored.
- A backticked span such as `` `studio` `` alone or a path: not a command; only spans whose words start with `studio `,
  `midigenesis `, `midigenesis_ws ` or `midigenesis_mcp` count.
- The entries are frozen: the audit reads them and never writes them.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST have one row per IA catalogue item of kind `action` or `dialog`, with id, kind, name and
  coverage (`studio: <command>`, `planned: R6-NNN`, `none: <reason>` or `unmapped`).
- **FR-002**: The audit MUST have one row per `midigenesis` command and subcommand and per `midigenesis_ws` command
  outside `studio`, read from the programs' `--help` usage lines, with coverage (`studio: <command>`,
  `planned: R6-NNN`, `legacy only: <reason>` or `unmapped`).
- **FR-003**: The audit MUST have one row per MCP tool of the committed tool catalogue fixture, with coverage
  (`studio: <command>`, `planned: R6-NNN`, `mcp only: <reason>` or `unmapped`); coverage may be given per tool or per
  name prefix (the exact name wins).
- **FR-004**: The audit MUST have one row per (experiment entry, backticked command) pair, classified `studio`,
  `planned: R6-NNN` or `violation`; violations MUST be counted in the summary and listed in the Markdown.
- **FR-005**: Every studio command named by a coverage or an experiment row MUST exist in the studio command catalog,
  unless the row is `planned`; the check fails otherwise.
- **FR-006**: The audit (JSON and Markdown) MUST be generated from its inputs (IA catalogue, studio catalog, help
  output, MCP tool fixture, experiment entries and the coverage map); a governance check MUST fail when the committed
  files differ from a fresh generation, when a row is `unmapped`, when a coverage names an unknown or stale id, or
  when a violation is missing from the Markdown.
- **FR-007**: A docs check MUST confirm from the committed audit that every IA action and dialog and every legacy
  command has a row and that the summary counts equal the row counts.
- **FR-008**: The coverage map MUST be the one hand-edited input; it lives with the tests, never in the generated
  files.
- **FR-009**: Offline only: no provider, no network, no spend; the frozen experiment entries are read only.

### Key Entities

- **Audit row**: section (ia, legacy, mcp, experiment), id or command, kind, name, coverage kind, coverage value,
  entry id (experiment rows).
- **Coverage map**: id or command or prefix to coverage; planned studio commands to their R6 id.
- **Summary**: counts per section and coverage kind, violations, unmapped.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of IA actions and dialogs, legacy commands and MCP tools have a row with a coverage other than
  `unmapped`.
- **SC-002**: 100% of backticked commands in the 42 frozen experiment entries have a row; the violation count is
  reported (expected 0).
- **SC-003**: A planted unmapped item, a planted stale map entry, a planted unknown studio command and a planted hidden
  violation each make the check fail (self-test).
- **SC-004**: The named tests `governance.r6_studio_action_audit` and `docs.r6_studio_action_audit` pass.

## Assumptions

- The IA catalogue counts in the plan (69 actions, 62 dialogs) were written before the catalogue grew; the audit reads
  the counts from the file (70 and 63 today).
- Legacy commands stay available; listing one as `legacy only` does not remove it.
- Predecessor: R6-062 (MG-684, passed): the studio command catalog in machine-readable form (`studio --help --json`)
  is an input; the experiment entries are the frozen `docs/lab/round6/experiments-r6.md` (42 entries).
- Out of scope: adding studio commands (each has its own feature), editing the frozen entries.
