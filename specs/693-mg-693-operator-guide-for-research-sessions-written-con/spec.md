# Feature Specification: Operator guide for research sessions (written contract, no enforcement)

**Feature Branch**: `feat/mg-693-operator-guide`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-693 (R6-181). Operator guide for research sessions (written contract, no enforcement). Why: theme T30 (Claude Code sessions as experiment operators); informs paper reasons C20-R3, C20-R4 (moves no claim reason). Who: the engineering lead, feature agents and the research lead. What must be true when done: a research session has one short, written procedure for producing recorded, frozen, replayable results (C20-R3), and the steps that make results trustworthy are named in one place (C20-R4). Basis: Pineau et al. 2021, arXiv:2003.12206; Sandve et al. 2013, doi:10.1371/journal.pcbi.1003285. Acceptance: the guide covers offline providers, recording through the client, freeze before run, plan, replay and the stop rule; every op.py verb, studio command and skill it names exists in op-cli.md, the R6-062 catalog and .claude/skills/; it states that no guard is used; docs.r6_operator_guide_commands passes. Failure that must be detectable: the guide names a command, verb or skill that does not exist, or omits freeze-before-run or replay."

## Context

The plan entry is `#### MG-693` in docs/lab/engineering/rounds/round6/round6-plan.md (research id R6-181, prompts at
docs/lab/round6/prompts.md#r6-181). A research session is a Claude Code session opened on the research worktree, either
in the Claude desktop app (Code tab) or as a terminal `claude` session started in the same folder. Neither needs a
command-line flag, a hook or any `.claude/` settings change.

Several things the guide must name are delivered by later features that depend on this one: the operator wrapper
`op.py` and its reference page op-cli.md (MG-729, R6-182), the hash-chained transcript and `op.py verify --chain`
(MG-737, R6-184), agent-free replay (MG-740, R6-185), the Python studio client `scripts/experiments/studio.py` with
`op.py new-experiment` and `op.py freeze` (MG-752, R6-196), the provider commands `studio provider select` (MG-685,
R6-063), `studio replay` (MG-697, R6-070) and the r6-* project skills (MG-810, R6-187). The guide names them as the
plan states and marks each one as planned with its MG id until its source exists.

## Clarifications

### Session 2026-12-05

- Q: Is the guide enforced? → A: No. No safety guard is used (owner decision 2026-12-03): no hook, settings entry,
  marker file or command-refusing profile; the session works under the desktop app's ordinary permission prompts. An
  operator trail is cited only when its transcript chain verifies, its entry was frozen, its agent-free replay (R6-185)
  is identical and its result equals the agent-free pipeline result; that checks outcomes, not behaviour, and the
  pipeline stays the source of record.
- Q: May the research session commit? → A: Yes, its own docs/lab/** files on its own branch with ordinary git and the
  app's normal prompts. Product-side results under docs/lab/engineering/rounds/round6/results/ are committed by the
  engineering lead after replay and pipeline comparison.
- Q: Where do studio write commands run? → A: Only against the scratch copy of the fixture project the plan names
  (`--project out/r6-operator/<session>/proj`), never the repository's fixtures, so replay can recreate the state.
- Q: Does operator evidence involve spending or going online? → A: No. The client and op.py offer `studio provider
  select` only with `mock:` or `replay:` arguments and have no verb that records consent, raises a budget or opens a
  non-loopback connection; a trail is cited only when every recorded provider call used a mock or replay arm. A paid or
  live-local operator run is an optional extension (not part of pass; needs a new owner cap).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound
  connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A research session follows one written procedure (Priority: P1)

The research lead opens a research session and points it at the operator guide. The session reads one short page that
tells it, in order, how to produce a result that can count as evidence: offline providers only, work under docs/lab/**,
reach the studio through the recording client, scaffold and fill the preregistration, freeze before the first run, show
the dry-run plan, run, verify the transcript chain, replay agent-free, report hashes and outcomes as written, and stop
on any unexpected exit code or replay mismatch.

**Why this priority**: Without one written procedure each session improvises, and results cannot be compared or cited
(C20-R3, C20-R4).

**Independent Test**: A reviewer reads the guide and finds every required topic as its own numbered step or section:
offline providers, recording through the client, freeze before run, plan, replay and the stop rule; the docs test
`docs.r6_operator_guide_commands` confirms each required topic heading is present.

**Acceptance Scenarios**:

1. **Given** the committed guide, **When** a reader looks for the offline-provider rule, the recording client, the
   freeze-before-run rule, the dry-run plan, agent-free replay and the stop rule, **Then** each is present as a
   numbered step under its own heading.
2. **Given** the committed guide, **When** a reader looks for whether anything enforces it, **Then** the guide states
   that no safety guard is used (owner decision 2026-12-03): no hook, settings entry, marker file or command-refusing
   profile, and that nothing reads the guide at run time.
3. **Given** a guide from which the freeze-before-run step or the replay step was removed, **When**
   `docs.r6_operator_guide_commands` runs, **Then** it fails and names the missing topic.

---

### User Story 2 - Every command the guide names is real or honestly marked planned (Priority: P1)

The engineering lead relies on the docs test to catch a guide that names an `op.py` verb, a studio command or a skill
that does not exist, so a session never follows a step that cannot run.

**Why this priority**: The plan names this as the failure that must be detectable.

**Independent Test**: `docs.r6_operator_guide_commands` reads the guide's command table and checks each row against its
source: op.py verbs against op-cli.md, studio commands against the committed R6-062 command catalog page, skills
against `.claude/skills/<name>/SKILL.md`, files against the repository tree.

**Acceptance Scenarios**:

1. **Given** a row with status `exists`, **When** the test runs, **Then** it passes only when the name is found in its
   source.
2. **Given** a row with status `planned: MG-NNN`, **When** its source does not list the name, **Then** the test accepts
   it; **When** the source already lists the name, **Then** the test fails and asks for the row to be marked `exists`
   (a stale planned marker).
3. **Given** a command mentioned in the guide text (an `op.py <verb>`, a code span starting with `studio `, a
   code span that is exactly a skill name `r6-*` or `speckit-*`, optionally with a leading `/`, or a
   `scripts/experiments/*.py` path) that has no row in the table, **When** the
   test runs, **Then** it fails and names the mention.
4. **Given** the seven planted guides of the contract (a missing command marked `exists`, an existing command marked
   planned, an untabled `op.py` mention, the freeze heading removed, the replay heading removed, the no-guard statement
   removed, a malformed status), **When** the test's self-test runs, **Then** all seven are rejected.

### Edge Cases

- op-cli.md does not exist yet: every op.py verb row must then be `planned`; a row marked `exists` fails.
- A studio command with a sub-command (`studio provider select`): matched against the catalog heading `## studio
  provider select` exactly.
- A row whose status is neither `exists` nor `planned: MG-NNN`: the test fails with the row named.
- The guide names `python -I scripts/experiments/studio.py op`: the path is a file row; the `op` part is the wrapper
  entry, covered by the op.py verb rows.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The guide MUST live at docs/lab/engineering/rounds/round6/operator/operator-contract.md and be short (at
  most 150 lines in total, command table included).
- **FR-002**: The guide MUST state who it is for (a research Claude Code session in the desktop app Code tab or a
  terminal `claude` session on the research worktree) and that neither needs a flag, a hook or a `.claude/` settings
  change.
- **FR-003**: The guide MUST tell the session to use offline mock (R6-032) and replay providers only, selecting them
  with `mock:` or `replay:` arguments, and that a trail is cited only when every recorded provider call used a mock or
  replay arm; no verb records consent, raises a budget or opens a non-loopback connection; 0 USD.
- **FR-004**: The guide MUST tell the session to write experiment scripts, MGL test songs, preregistration drafts and
  write-ups under docs/lab/** of its own worktree, to run studio write commands only against the scratch copy
  `out/r6-operator/<session>/proj`, and to leave product code, tests and frozen Round 6 entries to the engineering
  session. The session may commit its own docs/lab/** files on its own branch; product-side results under
  docs/lab/engineering/rounds/round6/results/ are committed by the engineering lead after replay and pipeline
  comparison.
- **FR-005**: The guide MUST tell the session to reach the studio through scripts/experiments/studio.py or `python -I
  scripts/experiments/studio.py op` so every call is recorded, and that direct binary calls are not recorded and do not
  count as operator evidence.
- **FR-006**: The guide MUST give the lifecycle: `op.py new-experiment`, fill all 23 fields of the
  docs/lab/round6/experiments-r6.md form, `op.py freeze` before the first run, never edit a frozen entry (a change is a
  new entry), show `op.py plan` before running, then `op.py run`.
- **FR-007**: The guide MUST tell the session, after a run, to verify the transcript chain (`op.py verify --chain`),
  replay it agent-free (`op.py replay`, R6-185) and report hashes and outcomes exactly as the runner wrote them.
- **FR-008**: The guide MUST give the stop rule: stop and report on any exit code outside the plan's expected set or any
  replay mismatch; never retry with changed arguments.
- **FR-009**: The guide MUST state that no safety guard is used (owner decision 2026-12-03), that the session works
  under the app's ordinary permission prompts, and that the guide is advice and a checklist, not a policy.
- **FR-010**: The guide MUST state when an operator result can be cited: the transcript chain verifies, the entry was
  frozen, the agent-free replay is identical and the result equals the agent-free pipeline result.
- **FR-011**: The guide MUST end with a command table listing every op.py verb, studio command, skill and script file
  it names, each with kind, name, status (`exists` or `planned: MG-NNN`) and source.
- **FR-012**: `docs.r6_operator_guide_commands` MUST fail when a row marked `exists` is not in its source, when a row
  marked planned is already in its source, when a command mentioned in the text has no row, when a row's status is
  malformed, when a required topic heading is missing, or when the no-guard statement is missing; it MUST run a planted
  negative self-test and report `r6_operator_guide_commands: OK <n> rows (<e> exists, <p> planned); self-test <k>/<k>
  planted rejected`.
- **FR-013**: The test MUST be offline, read-only and need no built binary (it reads committed files only).

### Key Entities

- **Operator guide**: the Markdown page; required topic headings and a command table.
- **Command row**: kind (`op.py verb`, `studio command`, `skill`, `file`), name, status, source.
- **Sources**: docs/lab/engineering/rounds/round6/operator/op-cli.md (op.py verbs, MG-729), the committed R6-062 catalog
  page docs/lab/reference/cli/command-catalog.md (studio commands), `.claude/skills/` (skills), the repository tree
  (files).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The guide contains the seven required topic headings of data-model.md (offline providers, where work
  goes, recording through the client, scaffold and freeze before the first run, plan then run, verify/replay/report,
  stop rule) and the no-guard statement: 8 of 8 present.
- **SC-002**: 100% of the commands, verbs, skills and script files named in the guide text have a table row, and 100% of
  rows resolve as their status says.
- **SC-003**: The self-test rejects 100% of its planted guides (7 of 7).
- **SC-004**: `ctest --preset windows-msvc-release -R "^(docs\.r6_operator_guide_commands)"` passes, and the count check
  `-N` gives Total Tests: 1. Evidence: the ctest log of that run (Release preset), recorded with the feature's gate
  manifest.

## Assumptions

- The guide is engineering-owned (it lives under docs/lab/engineering/) and is written now, before the wrapper, client,
  replay and skills exist; their names come from the plan entries MG-685, MG-697, MG-729, MG-737, MG-740, MG-752 and
  MG-810.
- The R6-062 catalog is read from its committed, generated page (kept fresh by `governance.r6_studio_catalog_docs`)
  rather than from `midigenesis_ws studio --help --json`, so the docs test needs no built binary.
- Owner rule 2026-12-04 (repository tooling is C++ and CMake; Python only for the experiment pipeline) applies: the
  docs test is a `cmake -P` script, not the `python -I` script the plan text names. Recorded as a divergence note.
- Offline only, zero outbound connections, 0 USD.
