# Feature Specification: CLI backend disables Claude Code built-in plugins in headless calls (MG-3768)

**Feature Branch**: `feat/mg-3768-cli-builtin-plugins-off`

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger MG-3768 (lead decision under decision 311). Claude Code loads built-in plugins (`<name>@builtin`) even in the
isolated headless child: version 2.1.332 loads cc-plugin-agents-md, cc-plugin-privacy and cc-plugin-plugin-authoring;
version 2.1.353 also loads cc-plugin-flag-gate, cc-plugin-flag and cc-plugin-verbs. The isolation void rule "plugins" therefore
voids every X3/X4 CLI cell. A no-send probe showed that a `--settings` value with `enabledPlugins` setting each of them to
false gives an init event with no plugins. AC-1: a planted init event listing built-in plugins still voids the cell (rule
unchanged). AC-2: the built `--settings` value contains disableAllHooks true and every known built-in plugin set false; an
optional no-send loopback probe shows plugins []. AC-3: no user, project or global Claude Code settings file is written.
AC-4: the prompt bytes sent are unchanged; only the recorded flags differ.

## Clarifications

### Session 2026-12-19

- Q: Does the usage reader's `/usage` call (MG-3662) get the new settings text too? → A: No; it sends no prompt, no cell is voided from it, and its contract is MG-3662's (out of scope).
- Q: In what order are the plugin names listed in the settings text? → A: By the CLI version they were first seen on (2.1.332 first), then by name: cc-plugin-agents-md, cc-plugin-plugin-authoring, cc-plugin-privacy, cc-plugin-flag, cc-plugin-flag-gate, cc-plugin-verbs.
- Q: Does a cell record gain a new field for the plugin list? → A: No; the recorded isolation flags carry the full settings text, which identifies cells before and after the change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A CLI cell starts with no built-in plugin loaded (Priority: P1)

A research lane runs an X3/X4 CLI cell through the Claude Code backend. Today Claude Code starts its built-in plugins, the
init event lists them and the cell is voided by the isolation rule "plugins", so no CLI cell of record can be produced. After
this feature the child's own command-line settings switch off every built-in plugin the project knows of, so the init event
lists no plugin and the cell is not voided for that reason.

**Independent Test**: Build the CLI child's command line for a valid invocation and read its `--settings` value: it holds
`disableAllHooks: true` and `enabledPlugins` with each of the six known built-in plugins set to false (AC-2).

**Acceptance Scenarios**:

1. **Given** a valid CLI invocation, **When** the command line is built, **Then** the value after `--settings` is exactly the
   recorded settings text of this feature (see FR-002), and no other argument changes.
2. **Given** the fake Claude Code child used by the tests, **When** a cell runs, **Then** the recorded arguments contain the
   new settings text and the prompt still reaches the child only on standard input, with the same byte count as before (AC-4).
3. **Given** the lead's no-send loopback probe 3 (Anthropic base address pointing at an unused loopback port, CONSENT-NOTE
   537ccbae), **When** it ran Claude Code 2.1.332 and 2.1.353 with this settings text, **Then** the init event listed no
   plugin; this is the live evidence for AC-2. This feature adds no automated live probe (FR-007, plan research R3).

### User Story 2 - The void rule keeps protecting the arm (Priority: P1)

A reviewer must be able to trust that a cell which did load a plugin is still voided, for example when a new Claude Code
version adds a built-in plugin that is not yet on the list.

**Acceptance Scenarios**:

1. **Given** a planted init event that lists any plugin, **When** the stream is parsed, **Then** the cell is void with rule
   "plugins" exactly as before (AC-1).

### User Story 3 - The flag change is recorded, nothing else is touched (Priority: P2)

**Acceptance Scenarios**:

1. **Given** any CLI cell record (studio provider record or real_validation cell record), **When** the cell runs, **Then** the
   recorded isolation flags show the new settings text, so cells before and after the change can be told apart.
2. **Given** a CLI run, **When** it ends, **Then** no Claude Code settings file (user, project, local or global) was created or
   changed and no `claude plugin` command was run (AC-3).

### Edge Cases

- A new CLI version adds a built-in plugin that is not on the list: it loads, the init event lists it and the cell is voided
  (rule "plugins"); the remedy is to add its name to the one versioned list.
- A name on the list that a given CLI version does not have is harmless: the setting simply matches nothing.
- The usage reader's `/usage` call (MG-3662) sends no prompt and is not subject to the void rule; it keeps its own settings
  text and is out of scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST keep one versioned list of known Claude Code built-in plugin names, in one place, with a note
  naming the CLI version in which each name was first seen and saying that a new CLI version can add names.
- **FR-002**: The `--settings` value passed to every headless CLI child MUST be
  `{"disableAllHooks":true,"enabledPlugins":{"<name>@builtin":false,...}}`, one entry per listed name in list order (first-seen CLI version, then name), built
  from that list; every place that builds or records the isolation flags (the child command line, the studio provider's
  per-cell flag record, and real_validation's cell flags and tool-loop extra arguments) MUST use the same value.
- **FR-003**: The void rule "plugins" MUST be unchanged: an init event listing any plugin voids the cell.
- **FR-004**: The feature MUST NOT write any Claude Code settings file and MUST NOT run `claude plugin disable` or any other
  `claude plugin` command.
- **FR-005**: The text sent to the model (system prompt and standard input) MUST be byte-identical to before; only the
  recorded flags change.
- **FR-006**: The change MUST be recorded as a behaviour change of the CLI arm with the CLI versions it was observed on, so
  cells recorded before and after it are never pooled without notice.
- **FR-007**: An optional no-send loopback probe test MAY exist (this feature does not add one; the lead's probe 3 is the
  live evidence); if one is added it MUST never contact the network (Anthropic base address
  `http://127.0.0.1:9`, a time limit), MUST be skipped when no `claude` is on PATH, and MUST carry a test label that keeps it
  out of CI and the gate's product guards.

### Key Entities

- **Built-in plugin list**: ordered names (for example `cc-plugin-agents-md`), each with the CLI version it was first seen on.
- **Settings text**: the one JSON value passed after `--settings`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of built CLI command lines carry the settings text with all six known built-in plugins set to false (AC-2).
- **SC-002**: The planted plugin init event still voids the cell with rule "plugins" (AC-1).
- **SC-003**: The recorded prompt byte count of the fake-child run is unchanged (15 bytes for the test prompt) (AC-4).
- **SC-004**: Zero Claude Code settings files are written and zero `claude plugin` commands appear in the code (AC-3).
- **SC-005**: The existing CLI argument, preflight, stream and factory tests pass.

## Assumptions

- The six names come from the lead's no-send probes on Claude Code 2.1.332 and 2.1.353 (ledger note, CONSENT-NOTE 537ccbae).
- The ledger scope "every built-in plugin the CLI reports" is met by the versioned list plus the unchanged void rule; asking
  the CLI for its plugin list at run time would need an extra CLI call and is not done.
- Research's ruling on the flag change is pending; the change is recorded so research can rule on pooling.
- The settings text is passed on the command line only, never through a file.
