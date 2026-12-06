# Feature Specification: Desktop-app operator walkthrough

**Feature Branch**: `feat/mg-752-877-client-runbooks` (group branch: MG-752, MG-810, MG-814, MG-807, MG-822, MG-877)

**Created**: 2026-12-06

**Status**: Draft

**Input**: User description: "MG-814 (R6-197): a walkthrough for the research lead that runs an experiment operator
session from the Claude desktop app (Code tab) first, with the terminal form beside each step, using only existing
wrapper verbs, catalogued studio commands and the r6-* skills, with no install step and no .claude/ settings edit,
checked by two docs tests." Scope and acceptance: ledger entry MG-814 and docs/lab/round6/prompts.md#r6-197.

Predecessors: MG-810 (operator skills) and MG-752 (studio client and experiment scaffold), both on this group branch;
MG-729 (operator wrapper) and MG-740 (agent-free replay) on main.

## Clarifications

### Session 2026-12-06

Autonomous run: answers from docs/lab/round6/prompts.md#r6-197, reversible lead decisions.

- Q: Should the walkthrough lead with the desktop app or the command line? → A: Desktop app (Code tab) first, as the owner works; every step has the terminal form beside it.
- Q: Does testing the walkthrough need a live Claude session? → A: No; the docs tests parse the commands and check them against the wrapper verb table, the studio catalog and the skill list.
- Q: Are engineering sessions affected? → A: No: nothing is installed in any worktree and no shared configuration changes.
- Q: Who reads the walkthrough? → A: The research lead and its Claude Code session; plain English, short sentences.
- Q: Does this feature contact a provider or change offline behaviour? → A: No: offline only, zero outbound connections, 0 USD; the mock arm is a pipeline check, never model evidence.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run one experiment cycle from the desktop app (Priority: P1)

The research lead opens the research worktree in the Claude desktop app (Code tab) and, following the walkthrough step
by step, scaffolds an experiment, edits it, freezes it, plans and runs it, verifies and replays the record and reports
the result, without installing anything, passing a command-line flag or changing a settings file.

**Why this priority**: It is the procedure the owner's research session uses; without it the skills and client are
not a complete, runnable procedure (paper reason C20-R3).

**Independent Test**: `docs.r6_operator_desktop_walkthrough` reads the walkthrough and checks every step.

**Acceptance Scenarios**:

1. **Given** the walkthrough, **When** the docs test reads each step, **Then** every step names a desktop-app form and a
   terminal form.
2. **Given** a command in the walkthrough, **When** the docs test checks it, **Then** it is an existing wrapper verb
   with accepted options (op-cli.md), a catalogued studio command (the R6-062 catalog), a runner call or an r6-* skill
   in .claude/skills/.
3. **Given** a planted walkthrough with an unknown verb, an unknown skill or a step without a terminal form, **When**
   the docs test runs on it, **Then** each defect is reported.

---

### User Story 2 - No install step and no settings change (Priority: P1)

The walkthrough never asks the reader to install a tool or plugin, edit a `.claude/` settings file, add a hook or pass
a permission flag; the app's ordinary permission prompts apply (owner decision 2026-12-03, no safety guard).

**Why this priority**: Engineering sessions and other worktrees must stay unaffected and the session must add no
outbound connection (paper reason C10-R1).

**Independent Test**: `docs.r6_operator_walkthrough_no_settings` scans the walkthrough.

**Acceptance Scenarios**:

1. **Given** the walkthrough, **When** the docs test scans it, **Then** it finds no install command (package managers,
   `pip install`, `npm install`, `winget`, `claude mcp add`, `/plugin install`), no `.claude/settings*.json` or hooks
   edit and no permission-bypass flag.
2. **Given** a planted walkthrough that adds a settings edit or an install command, **When** the docs test runs,
   **Then** the defect is reported.

---

### User Story 3 - Read the outputs and know when a result can be cited (Priority: P2)

The walkthrough tells the reader where the transcript (out/r6-operator/<session>/), the lock (prereg.lock.json) and
the results (docs/lab/experiments/<name>/results/) land, how to read a replay mismatch and a freeze lint finding, and
that a result can be cited only after an identical agent-free replay and equality with the agent-free pipeline result.

**Why this priority**: Reading results correctly matters, but it depends on stories 1 and 2.

**Independent Test**: `docs.r6_operator_desktop_walkthrough` checks that the named sections exist.

**Acceptance Scenarios**:

1. **Given** the walkthrough, **When** the docs test reads it, **Then** it finds the sections "Where things land",
   "Reading a replay mismatch", "Reading a freeze lint finding" and "When a result can be cited".

### Edge Cases

- A command line that uses a placeholder (`<name>`, `<session>`, `<entry>`, `<bin>`): checked with sample values.
- No built `midigenesis_ws`: studio command lines are checked against the catalog only when the host is built; without
  it the test prints `skip: midigenesis_ws not built` for those lines and still checks wrapper verbs, runner calls and
  skills.
- A skill renamed or removed later: the walkthrough test fails until the walkthrough is updated.
- The walkthrough mentions `.claude/skills/` (where the skills live) as a place to read, not to edit: allowed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The walkthrough MUST be docs/lab/engineering/rounds/round6/operator/desktop-app.md, in plain English with
  short sentences, for the research lead and its Claude Code session.
- **FR-002**: Every step MUST give the desktop-app form (Code-tab session on the research worktree, a slash skill or a
  prompt) and the terminal form (`claude` started in the same folder, or the shell command) beside it.
- **FR-003**: The steps MUST follow the cycle scaffold, edit, freeze, plan, run, verify, replay, report, and use the
  skills r6-new-experiment, r6-plan-experiment, r6-run-experiment and r6-replay-verify.
- **FR-004**: Every command in the walkthrough MUST be an existing wrapper verb with accepted options, a runner call, a
  catalogued studio command or an r6-* skill; `docs.r6_operator_desktop_walkthrough` checks this and that each step has
  both forms.
- **FR-005**: The walkthrough MUST contain no install step, no `.claude/` settings or hook edit and no permission flag;
  `docs.r6_operator_walkthrough_no_settings` checks this.
- **FR-006**: The walkthrough MUST say where transcripts, locks and results land, how to read a replay mismatch and a
  freeze lint finding, and when a result can be cited.
- **FR-007**: Offline only: the walkthrough uses only offline, mock or replay providers, adds no outbound connection
  and spends 0 USD; a mock run is a pipeline check, never model evidence; no product code change and nothing installed
  in any worktree.
- **FR-008**: Both docs tests MUST report planted defects (unknown verb, unknown skill, step without a terminal form,
  install step, settings edit).

### Key Entities

- **Walkthrough step**: a numbered step with a desktop-app form, a terminal form and optional command lines.
- **Command line**: a line of a fenced `sh` block or an inline `/r6-*` skill call.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of walkthrough steps name both a desktop-app and a terminal form.
- **SC-002**: 100% of walkthrough commands resolve to an existing verb, runner call, catalogued command or skill.
- **SC-003**: 0 install steps and 0 settings edits in the walkthrough; 5 of 5 planted defects reported.
- **SC-004**: `ctest --preset windows-msvc-release -R "^(docs\.r6_operator_desktop_walkthrough|docs\.r6_operator_walkthrough_no_settings)"` passes.

## Assumptions

- The research worktree is `.claude/worktrees/research-paper` (any research worktree works the same way).
- The checks reuse the wrapper's own verb and option tables, as the MG-810 skill checks do.
- No live session is needed to test the walkthrough; the tests parse it.
