# Feature Specification: Machine-readable command catalog from the registration table

**Feature Branch**: `feat/mg-684-command-catalog`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-684 (R6-062), preamble S1. Machine-readable command catalog from the registration table. Why: theme T15 (Scriptable studio CLI for experiments); informs paper reasons C20-R2, C11-R1 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. Behaviour: a Claude Code session discovers every studio command and its contract from the CLI itself, without reading source, and no experiment can name an instrument outside the one command table (C20-R2). Basis: Yang et al. 2024, arXiv:2405.15793."

## Context

Round 6 makes the studio command family (`midigenesis_ws studio ...` and the Qt-free host `midigenesis_studio_core studio ...`,
R6-061) the one scriptable surface that every experiment and agent uses. Later Round 6 features add command groups to the
one registration table of that family. Agents (a Claude Code session, the experiment runner, scripted clients) need to
discover each command and its contract from the CLI itself; the agent-computer-interface literature (Yang et al. 2024,
arXiv:2405.15793) reports that concise commands with documented arguments and informative feedback change agent task
success. This feature makes the catalog machine-readable, keeps the user documentation generated from it, and adds a
coverage check so no frozen experiment entry names an instrument outside the one command table. It informs paper reasons
C20-R2 and C11-R1 and moves no claim reason.

## Clarifications

### Session 2026-12-05

- Q: Which schema dialect do the catalog's parameter and output schemas use? → A: The JSON Schema draft 2020-12 subset already used by the MCP schema validator; no new dependency.
- Q: Is the catalog format stable? → A: Versioned `mg.studio.catalog/1`; additions bump the minor field; removals need a deprecation entry.
- Q: How do later command groups get into the catalog? → A: Each is registered by its own studio_<group> registration row; the catalog is never edited per group, and the coverage check and `cli.r6_studio_catalog_sufficiency` rerun at every gate, so a missing experiment action means a feature broke the rule.
- Q: Why is catalog sufficiency an acceptance test and not an experiment? → A: It measures the tool itself and is expected to hold by construction (lead decision D4); it is an acceptance test that fails the gate, not a preregistered entry.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Discover every studio command from the CLI (Priority: P1)

An agent runs `midigenesis_ws studio --help --json` (or the same on `midigenesis_studio_core`) and receives one JSON
document that lists every registered studio command with its full contract: identifier, one-line summary, parameter
schema, output schema including the possible `result.outcome` values, side-effect class (read, propose, write,
provider), whether it needs consent, budget, a base revision or a persistent project, the exit codes it can return (only
from the R6-061 exit-code table) and at least one runnable example. `studio <group> --help --json` narrows the listing to
the commands of one group.

**Why this priority**: Without the catalog an agent must read source to use the CLI; every other story builds on it.

**Independent Test**: `cli.r6_studio_help_json` runs both hosts with `studio --help --json`, compares the listing with the
registration table and checks the group filter and the unknown-group refusal; `core.r6_studio_catalog_schema` checks the
catalog contents for completeness without any host process.

**Acceptance Scenarios**:

1. **Given** the studio registration table with N registered commands, **When** an agent runs `studio --help --json` on
   either host, **Then** the command exits 0, prints exactly one JSON envelope on stdout whose result is a catalog of
   schema `mg.studio.catalog/1` with exactly N command entries, one per registered command, in registration order.
2. **Given** the catalog, **When** each entry is inspected, **Then** it carries a parameter schema and an output schema
   in the supported JSON Schema subset, the list of `result.outcome` values (empty when the command reports no verdict),
   a side-effect class from {read, propose, write, provider}, the consent, budget, base-revision and persistent-project
   needs, a non-empty set of exit codes that are all in the R6-061 table and include 0, 1 and 2, and at least one example
   whose expected exit code is one of the entry's exit codes.
3. **Given** a registration table in which one command lacks a parameter schema, an output schema, a side-effect class or
   an example, **When** the catalog is built, **Then** that entry is still listed (the count still equals the table) but
   marked incomplete with the missing fields named, and `core.r6_studio_catalog_schema` fails.
4. **Given** the same registration table, **When** `studio --help --json` runs on `midigenesis_ws` and on
   `midigenesis_studio_core`, **Then** both list the same command entries; only the host block (program name and whether
   a persistent project store is available) differs.
5. **Given** a group name that is the first word of at least one registered command, **When** an agent runs
   `studio <group> --help --json`, **Then** only the commands of that group are listed; **Given** a word that names no
   registered command or group, **When** the agent runs `studio <word> --help --json`, **Then** the envelope reports
   `studio.usage.unknown_command` with exit 2 and nothing else runs.
6. **Given** a person at a terminal, **When** they run `studio --help` without `--json`, **Then** the existing plain-text
   usage is printed with exit 0 (unchanged behaviour).

---

### User Story 2 - Generated user documentation that cannot go stale (Priority: P2)

A person reads `docs/cli/command-catalog.md`, which is generated from the same catalog. A governance check fails
whenever the page differs from what the current registration table would generate, so a feature that registers a
command and forgets the page is caught at its gate.

**Why this priority**: People and reviewers need a readable catalog; staleness must be detectable mechanically.

**Independent Test**: `governance.r6_studio_catalog_docs` regenerates the page in memory and compares it byte for byte
with the committed page; planted stale and removed-entry pages must be refused.

**Acceptance Scenarios**:

1. **Given** the committed `docs/cli/command-catalog.md` and the current registration table, **When**
   `governance.r6_studio_catalog_docs` runs, **Then** it passes when the page equals the generated text and fails, naming
   the first differing line, when it does not.
2. **Given** a registration table to which one command was added after the page was generated, **When** the docs check
   runs, **Then** it fails as stale; **When** the page is regenerated with the documented regenerate command, **Then**
   the check passes and the catalog minor version shown on the page has grown.
3. **Given** a page whose recorded catalog minor version is larger than the current catalog's (a command was removed
   without a deprecation entry), **When** a regeneration is attempted, **Then** it is refused with a message naming the
   deprecation rule and the page is left unchanged.

---

### User Story 3 - No experiment names an instrument outside the one command table (Priority: P2)

A research lead or the lead at merge relies on `governance.r6_studio_catalog_covers_entries`: it reads every frozen
experiment entry of `docs/lab/round6/experiments-r6.md` (entries found from the file's `## Enn` headers at run time,
never a fixed range) and the instrument (design) text of every Round 6 feature, and fails when a studio command named
there is not registered, unless an owning feature is still pending (then it is listed as `planned: R6-NNN`), and when a
text names a non-legacy `midigenesis <cmd>` research command instead of a studio command.

**Why this priority**: This is the guard that makes C20-R2 (one command table for every instrument) checkable.

**Independent Test**: The check runs on the repository texts and on planted fixture texts in the same test.

**Acceptance Scenarios**:

1. **Given** the repository's experiment entries, feature texts and ledger, **When** the coverage check runs, **Then** it
   passes, prints one line per referenced studio command (registered, or `planned: R6-NNN` with the pending owner) and a
   summary count.
2. **Given** a planted experiment entry that names an unregistered studio command and whose owning features have all
   passed, **When** the check runs on it, **Then** it fails and names the entry and the command.
3. **Given** a planted entry that names `midigenesis bench` (a research command outside the legacy `midigenesis`
   commands), **When** the check runs on it, **Then** it fails and names the entry and the command.
4. **Given** a planted entry naming an unregistered studio command whose owning feature is still pending, **When** the
   check runs on it, **Then** it passes and lists the command as `planned: R6-NNN`.
5. **Given** a planted entry that names only registered studio commands and legacy `midigenesis` commands, **When** the
   check runs, **Then** it passes.

---

### User Story 4 - The catalog alone is enough to drive every command (Priority: P1)

A fixed, catalog-only client (no language model, no knowledge of the source) reads `studio --help --json`, runs every
catalogued command's documented example and gets the documented exit code and output that validates against the
documented output schema, for 100% of examples; for each command it derives invalid inputs from the parameter schema
(one required parameter missing, one parameter of a wrong type) and gets the documented invalid-parameter usage code.
The same client then drops the examples and builds an invocation from the schema alone; that schema-only success rate
is printed in the test log and not asserted.

**Why this priority**: It is the acceptance test that the catalog is sufficient for agents (formerly experiment E25, now
a CTest acceptance test with no experiment entry); it fails the gate when a feature registers a command whose contract
is wrong.

**Independent Test**: `cli.r6_studio_catalog_sufficiency` runs the client against the built hosts.

**Acceptance Scenarios**:

1. **Given** the catalog printed by `midigenesis_ws studio --help --json`, **When** the client runs each example with its
   placeholders filled from the catalog's placeholder table, **Then** every run returns the example's documented exit
   code and, for exit 0, a JSON envelope whose result validates against the entry's output schema (100% of examples, or
   the test fails naming the command).
2. **Given** an entry whose parameter schema has a required parameter, **When** the client sends the parameters with that
   one parameter missing, **Then** the command returns the catalog's documented invalid-parameter code
   (`studio.usage.params`, exit 2) and changes nothing.
3. **Given** an entry whose parameter schema declares at least one parameter, **When** the client sends one parameter
   with a wrong JSON type, **Then** the command returns `studio.usage.params` with exit 2.
4. **Given** the catalog with examples removed, **When** the client builds each invocation from the parameter schema
   alone, **Then** the success rate is printed as `schema-only ablation: <k>/<n>` and does not decide pass or fail.
5. **Given** the Qt-free host, **When** the client runs every example that does not need a persistent project, **Then**
   the same exit codes and schema-valid outputs result; examples that need a persistent project are counted as skipped
   on that host, with the count printed.

### Edge Cases

- A later feature registers a command without catalog metadata: the entry is listed but marked incomplete;
  `core.r6_studio_catalog_schema` and `cli.r6_studio_catalog_sufficiency` fail at that feature's gate (detectable, never
  silent).
- A command that needs a persistent project: its example uses the `{project}` placeholder; the client creates the
  project with the setup recipe the catalog documents; the Qt-free host skips it with a printed count.
- A reference with alternatives (`studio mgl repair|validate`) counts each alternative as its own reference; a bare
  group reference (`studio mgl`) is covered when at least one registered command belongs to that group.
- A reference without command words (`studio --help --json`) is not a command reference and is ignored.
- `--help --json` together with `--project` or `--input` lists the catalog and opens no song.
- A text names an experiment feature id that is not in the Round 6 id map: the owner is unknown, so an unregistered
  command there is a defect (never planned).
- Parameters that the schema refuses never reach the command (no partial work, no write).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio --help --json` on `midigenesis_ws` and `midigenesis_studio_core` MUST print one `mg.studio.cli/1`
  envelope (command `help`, ok true, exit 0) whose result is a catalog of schema `mg.studio.catalog/1` generated at run
  time from the registration table, with one entry per registered command (count equal to the table) in registration
  order; no catalog text is edited per command group.
- **FR-002**: Every catalog entry MUST carry: id (the command words), group (first word), summary, parameter schema,
  output schema, outcome values, side-effect class (read | propose | write | provider), needs (consent, budget,
  base revision as none | optional | required, persistent project), exit codes (each with its key and meaning from the
  R6-061 table) and one or more examples (argument list using catalog placeholders, expected exit code, one-line
  description); a command that reports a verdict does so in `result.outcome` with exit 0 (never a new exit code) and
  its entry lists every possible outcome value; a command registered without one of the required fields MUST be listed with `complete: false` and the
  missing fields named.
- **FR-003**: The catalog MUST state its version as `mg.studio.catalog/1` with a minor number equal to the number of
  entries; a removed command MUST stay listed as a deprecation entry, so the minor number never decreases.
- **FR-004**: The catalog MUST include the full R6-061 exit-code table, the placeholder table (`{song}`, `{outdir}`,
  `{project}` with its setup recipe) and the documented invalid-parameter error (`studio.usage.params`, exit 2); no new
  exit code is introduced.
- **FR-005**: `studio <group> --help --json` MUST list only the entries whose id starts with the given words (or, when
  none, the one command the words name); an unknown word MUST return `studio.usage.unknown_command` with exit 2.
- **FR-006**: Before a command runs, its parameters MUST be validated against its catalog parameter schema; a mismatch
  MUST return `studio.usage.params` (exit 2) without opening or changing the song. Commands registered without a
  parameter schema keep their previous behaviour (and are reported incomplete per FR-002).
- **FR-007**: `docs/cli/command-catalog.md` MUST be generated from the catalog (host-independent text) by a documented
  regenerate command; `governance.r6_studio_catalog_docs` MUST fail when the committed page differs from the generated
  text; regeneration MUST refuse to lower the recorded minor number.
- **FR-008**: `governance.r6_studio_catalog_covers_entries` MUST read every `## Enn` entry of
  `docs/lab/round6/experiments-r6.md` and the design (plan prompt) text of every `## R6-NNN` section of
  `docs/lab/round6/prompts.md`, extract studio command references from code spans (`studio ...`,
  `midigenesis_ws studio ...`, `midigenesis_studio_core studio ...`) and `midigenesis <cmd>` references, and fail on
  (a) an unregistered studio command none of whose owning features (the entry's Features field, or the section's own
  R6 id, mapped to its MG id through the Round 6 id map) is pending in the ledger (any ledger state other than
  `pass` counts as pending), and (b) a `midigenesis <cmd>` whose command is not one of the legacy `midigenesis`
  commands; unregistered commands with a pending owner are listed as `planned: R6-NNN`.
- **FR-009**: The coverage check MUST include planted cases (unregistered command with passed owners, `midigenesis bench`,
  pending owner, clean entry, unregistered command in a feature design text whose feature passed) and fail when any planted case is not classified as expected.
- **FR-010**: `cli.r6_studio_catalog_sufficiency` MUST run, using only the printed catalog, every example (100% must
  return the documented exit code and schema-valid output), the schema-derived invalid inputs (required missing, wrong
  type; each must return `studio.usage.params`, exit 2), and report the schema-only ablation rate without asserting it.
- **FR-011**: The feature MUST stay offline (no provider, no network, 0 USD), keep the catalog code in the Qt-free studio
  library so the core-only build produces `midigenesis_studio_core` with the catalog, and put no user paths or
  credentials into the catalog, the page or the evidence.
- **FR-012**: The new checks MUST be C++ programs registered with CTest (owner rule 2026-12-04: no new Python tooling).

### Key Entities

- **Catalog** (`mg.studio.catalog/1`): version (minor), host block, exit-code table, placeholder table, invalid-parameter
  error, command entries.
- **Command entry**: id, group, summary, parameter schema, output schema, outcomes, side-effect class, needs, exit codes,
  examples, deprecated note, completeness.
- **Command reference**: source (entry id or R6 section), command words, owning features, classification (registered,
  planned, defect).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The catalog lists 100% of registered commands (entry count equals the registration table count on both
  hosts) and 100% of entries are complete.
- **SC-002**: 100% of documented examples return the documented exit code with schema-valid output in the catalog-only
  client; 100% of schema-derived invalid inputs return the invalid-parameter usage code.
- **SC-003**: The docs check detects 100% of planted stale pages and the coverage check classifies 100% of its planted
  cases as expected (the unregistered-command and `midigenesis bench` cases fail).
- **SC-004**: The five named tests (`core.r6_studio_catalog_schema`, `cli.r6_studio_help_json`,
  `governance.r6_studio_catalog_docs`, `governance.r6_studio_catalog_covers_entries`,
  `cli.r6_studio_catalog_sufficiency`) pass in the Release suite and the full Release suite stays green.
- **SC-005**: Zero outbound connections and 0 USD spent by every named test.

## Assumptions

- Predecessors R6-061 (studio command family, MG-662) is merged; R6-249 and R6-250 are not needed by this feature's
  behaviour.
- The catalog's schema dialect is the JSON Schema draft 2020-12 subset already accepted by the MCP schema validator; no new
  dependency.
- "Legacy `midigenesis` commands" are the commands the `midigenesis` executable has today (generate, validate, analyze,
  render, export, av, midi-export, batch, campaign, reproduce, catalog, presets, aliases, strategies, preview, pipeline,
  mgl, judge, adherence, listen); `midigenesis` gains no new command in Round 6.
- A command group's own feature registers its catalog metadata in its own registration row; this feature fills the
  metadata of the built-in commands (info, snapshot, do).
- Evidence goes under `.autonomy/evidence/MG-684/`.
