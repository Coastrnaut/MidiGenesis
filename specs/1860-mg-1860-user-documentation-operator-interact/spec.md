# Feature Specification: Studio action audit rows relabelled to existing studio commands (MG-1860)

**Feature Branch**: `feat/g-docs-2` (group branch; spec folder `specs/1860-mg-1860-user-documentation-operator-interact`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: User description: "MG-1860 (user documentation, operator: interact; source CAP-0342 / R-IDEA-6386), narrowed
2026-12-20 under owner decision 322. AC-1: Every audit row marked planned in the studio action audit whose action already
has a headless studio command is marked studio with that command, and the audit fails when a row marked studio has no
command or a planned row names a feature that has passed. Test backlog.cap_0342.ac01_cover_remaining_studio_action_headle
[fail: A planned row is relabelled studio with no command and the audit passes.] Rows that need new studio commands
belong to MG-3783."

**Background**: the studio action audit lists every window action and dialog, every command of the older command lines
and every MCP tool, and says how an operator does the same thing without the window: with a named studio command
(`studio`), not yet (`planned`, naming the feature that adds it), or never, with a reason. Today 36 rows are `planned`.
35 of them name MG-685 or MG-691, which have both passed, so the audit claims work is still to come although most of
those actions already have a studio command (for example `studio export`, `studio analyze`, `studio consent record`,
`studio keys import`, `studio album check`). An operator reading the audit is told a headless path is missing when it
exists. Nothing stops a planned row from naming a passed feature.

## Clarifications

### Session 2026-12-20

Autonomous run: each answer is a reversible lead default under CLAUDE.md, reported in the agent's summary.

- Q: Which studio command covers a window action that has several near matches? → A: The command that does the action's
  musical or recorded effect headless: the consent dialogs map to `studio consent record`, the AI connection and the
  provider hand-off to `studio provider select`, the payload inspector and "Send again" to `studio provider send` (its
  dry run shows the outbound content; a resend is always the person's explicit new send), the export dialogs to
  `studio export` and "Export evaluation" to `studio analyze`.
- Q: What do rows with no studio command name? → A: `planned:MG-3783`, the split feature that adds them (midigenesis
  render, midigenesis_ws album history, metrics, set and show, MCP export.audio_preview, export.lanes and
  metrics.styles).
- Q: Does the passed-feature rule cover the experiment command list (`planned_commands`) too? → A: Yes. Every planned
  value in the hand-edited map is checked, whether or not a row uses it today; the four stale entries naming passed
  features (analyze, bench, lab, theory) are removed because those studio commands now exist.
- Q: Where does the acceptance test plant its defects, without touching the committed map? → A: In a scratch copy of the
  audit's five read-only inputs (IA catalogue, MCP tool list, experiment entries, coverage map, ledger) under the test's
  work folder, used as the check's root; the committed files are never edited by the test.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The audit names the existing studio command (Priority: P1)

An operator looks up a window action or an older command in the studio action audit to learn how to do it headless.
Where a studio command already does it, the row names that command instead of saying it is planned.

**Why this priority**: it is the correction the audit needs; a wrong `planned` row sends the operator looking for a
command that already exists.

**Independent Test**: regenerate the audit; no row is `planned` with a passed feature, and every relabelled row names a
command in the studio command catalog.

**Acceptance Scenarios**:

1. **Given** the committed audit, **When** the operator reads the rows that were planned under MG-685 or MG-691 and have a
   studio command, **Then** each is marked `studio` with that command.
2. **Given** the rows with no studio command today, **When** the operator reads them, **Then** each is still `planned`
   and names MG-3783.
3. **Given** the audit, **When** its check runs, **Then** it reports 0 defects and the planned count is 8 rows plus the one
   experiment row that names the pending MG-805.

### User Story 2 - The audit refuses a stale or false label (Priority: P1)

A maintainer edits the map. The audit check fails when a row is marked `studio` with a command the studio does not have,
and when a planned value names a feature the ledger records as passed.

**Why this priority**: without the rule the audit drifts back into claims nobody checks; the ledger acceptance names it.

**Independent Test**: the check's self-test plants a studio row with an unknown command and a planned row naming a passed
feature; both are reported. The acceptance test also plants both in a copy of the real map and expects the check to fail.

**Acceptance Scenarios**:

1. **Given** a planned row relabelled `studio` with a command that is not in the studio catalog, **When** the audit check
   runs, **Then** it fails with an `unknown_command` defect naming the row.
2. **Given** a planned row (or a `planned_commands` entry) naming a feature whose ledger state is pass, **When** the audit
   check runs, **Then** it fails with a `planned_passed` defect naming the row and the feature.
3. **Given** a planned row naming a pending feature, **When** the audit check runs, **Then** it is accepted.

### Edge Cases

- A planned value naming an older R6-NNN plan id has no ledger state; it is accepted as before.
- A ledger that cannot be read is already a `ledger` defect; the passed rule then has nothing to check and adds nothing.
- An MCP prefix key (`export.*`) and an exact key (`export.lanes`) both exist: the exact key wins, so one tool of a family
  can stay planned while the rest are `studio`.
- The relabel changes no command, no window action and no product behaviour; only the map and the generated audit change.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every audit row marked planned whose action has a headless studio command today MUST be marked `studio`
  with that command in the hand-edited map, and the generated audit (JSON and Markdown) MUST be regenerated.
- **FR-002**: Rows with no studio command MUST stay `planned` and name MG-3783.
- **FR-003**: The audit check MUST keep failing a row marked `studio` whose command is not in the studio catalog
  (`unknown_command`).
- **FR-004**: The audit check MUST fail (`planned_passed`) when a planned value in the map, in a row or in the
  `planned_commands` list, names an MG feature whose ledger state is `pass`.
- **FR-005**: The check's self-test MUST plant both defects and see them reported, and a clean planted tree MUST stay
  clean.
- **FR-006**: The acceptance test `backlog.cap_0342.ac01_cover_remaining_studio_action_headle` MUST run the audit check on
  the real inputs (expecting 0 defects and no planned row naming a passed feature) and on a copy of the map in a scratch
  copy of the audit inputs, with a planted studio row without a command and a planted planned row naming a passed feature (expecting both defects and a failing
  exit).
- **FR-007**: The audit MUST stay offline and read files only; the only programs it starts are the product tools' own
  `--help` listings, as before.

### Key Entities

- **Audit row**: one window action or dialog, older command or MCP tool, with its coverage (`studio`, `planned`, `none`,
  `legacy`, `mcp`) and value (a studio command, an MG id or a reason).
- **Coverage map**: the one hand-edited input naming each row's coverage.
- **Ledger state**: the state of an MG feature (`pass`, `pending`, ...), read only.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 audit rows are planned with a passed feature (from 35 today).
- **SC-002**: 27 rows move from planned to `studio` (mapping in research.md); exactly the 8 rows listed in FR-002 stay planned under
  MG-3783.
- **SC-003**: Both planted defects (studio without a command, planned naming a passed feature) are detected in 100% of the
  self-test and acceptance-test runs, and the real audit reports 0 defects.

## Assumptions

- MG-685 and MG-691 are recorded pass in the ledger; MG-3783 and MG-805 are pending.
- The studio command catalog (`midigenesis_ws studio --help --json`) is the list of studio commands.
- Rows mapped to `none`, `legacy` or `mcp` keep their reasons; this feature does not revisit them.
- New studio commands are MG-3783's scope and are not added here.
