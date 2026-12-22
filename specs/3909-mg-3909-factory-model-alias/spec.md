# Feature Specification: Factory CLI arms may name a model alias

**Feature Branch**: `feat/factory-model-alias`

**Created**: 2026-12-22

**Status**: Draft

**Ledger id**: MG-3909 (predecessors MG-3656, MG-3665, MG-3798)

**Input**: Owner decisions 348 ("the switch to latest opus is worth it, just make it happen and engineer it for music
asap") and 350 ("i want songs switched to 5.6 as soon as its ready, not worried about fair comparisons"), relayed by the
PM on 2026-12-22. Today every factory arm pins `"model": "claude-opus-5-5"`. The installed Claude Code CLI 2.1.355 ships
`claude-opus-5-6`; a later CLI update that offers a newer Opus must need no code change.

## Clarifications

### Session 2026-12-22

Autonomous run (CLAUDE.md: no blocking questions); each answer is the recommended default, recorded as a reversible
lead decision.

- Q: Is the cell answered by the new model kept as a delivered song or held? → A: Kept as delivered (state replied),
  flagged with `model_boundary`; the owner is "not worried about fair comparisons", and nothing is resent.
- Q: Is the resolved model compared only within one invocation, or across later runs and reruns of the same folder? →
  A: Across the whole run folder: `model-resolved.json` persists, so a later `factory run` or `factory rerun` compares
  against it.
- Q: Does the alias rule apply to mock arms too? → A: No, `cli` arms only; a mock arm's model stays a free label and its
  pinned arm is unchanged.
- Q: Where does `factory models` find the package and its version for a native install? → A: The `--claude` path (or
  the `claude` program found on PATH by file lookup only) is the file scanned; the version is its file name when it
  sits in a `versions` folder, else the name of a same-size file in the sibling `../share/claude/versions` folder, else
  a `package.json` beside a `cli.js` bundle, else "unknown".
- Q: Which id per alias does the report call the likely resolution? → A: The highest version found in the family
  (`claude-opus-5-6` above `claude-opus-5-5`; dated snapshot ids and `[1m]`-style suffixes are listed but never chosen),
  always labelled "likely; the CLI resolves the alias at send time".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run songs on whatever Opus the CLI offers (Priority: P1)

The person (or Music) writes a factory arm with `"model": "opus"` instead of a fixed id. The plan, the plan hash the
person approves and the arm label all show that the arm names the alias `opus`, so the person knows they approve "the
newest Opus the CLI resolves", not one fixed id. The run sends with `--model opus`, and each cell's record says which
model actually answered.

**Why this priority**: it is the owner's decision; without it songs stay on 5.5 until code changes.

**Independent Test**: plan and run a two-cell alias arm over the planted fake Claude; the plan shows `alias: opus`, the
fake receives `--model opus`, and each record names the model the fake's init line reported.

**Acceptance Scenarios**:

1. **Given** an arm with `"route": "cli", "model": "opus"`, **When** the person runs `factory plan`, **Then** the plan
   is accepted, the printed plan and the pinned arm show `alias: opus`, and the label differs from a fixed-id arm's.
2. **Given** that plan approved with `factory consent`, **When** the run sends a cell, **Then** the command line
   carries `--model opus` and the cell record holds `model_alias` `opus` and `model_resolved` equal to the init line's model (for example
   `claude-opus-5-6`).
3. **Given** an arm with `"model": "gpt-4"` or `"model": "opus-latest"`, **When** it is sent on the CLI route, **Then**
   it is refused with `cli.model_invalid` and nothing is started.

---

### User Story 2 - Never mix models silently inside a run (Priority: P1)

If the CLI resolves the alias to a different model part-way through a run (the person updated Claude Code while it
ran), the run stops sending, records where the change happened and asks the person to approve again.

**Why this priority**: a batch whose songs come from two models without anyone noticing breaks every later reading of
the batch; owner rules forbid silent switches.

**Independent Test**: a planted fake answers cell 1 with `claude-opus-5-5` and cell 2 with `claude-opus-5-6` at one job;
the run pauses with `factory.model.resolved_changed` after cell 2, cell 3 is not sent, the boundary is recorded, and
after a new `factory consent` the run continues with cell 3 and never resends cell 1 or 2.

**Acceptance Scenarios**:

1. **Given** cell 1 answered by model A, **When** cell 2 is answered by model B, **Then** cell 2's reply is kept, its
   record is flagged with the boundary (from A to B), a boundary entry is written in the run folder, the run pauses with
   exit code 4 and code `factory.model.resolved_changed`, and no further cell starts.
2. **Given** a pending boundary, **When** `factory run` is started again without a new consent, **Then** it pauses at
   once with `factory.model.resolved_changed` and sends nothing.
3. **Given** a pending boundary, **When** the person runs `factory consent` with the plan hash, **Then** the consent
   records the accepted boundary (from, to, cell), the boundary is marked accepted, and the next `factory run` sends the
   remaining cells against model B.
4. **Given** a single cell whose stream shows two different assistant models, **When** it is parsed, **Then** the cell
   fails with `cli.model_swap` (as today for fixed ids).

---

### User Story 3 - See which models the installed CLI knows without sending (Priority: P2)

Before switching, the person runs `factory models` and sees the CLI version and the model ids and aliases found in the
installed package, with no send, no program start and no read of the person's Claude settings or credentials.

**Why this priority**: it tells the person whether `opus` can already reach the newer Opus; useful, not required to run.

**Independent Test**: point `factory models --claude DIR/claude.exe` at a planted fake package folder holding a file
with planted id strings; the output lists the planted ids, the newest per family and the version, and the fake program
is never started.

**Acceptance Scenarios**:

1. **Given** a planted package file containing `claude-opus-5-5`, `claude-opus-5-6` and `claude-sonnet-5-6`, **When**
   `factory models --claude <file>` runs, **Then** it prints the version (from the package's version folder or
   manifest), every id found, and per alias the newest id found, labelled as the likely resolution, and says the CLI
   resolves the alias at send time.
2. **Given** a path that does not exist or cannot be read, **When** the command runs, **Then** it exits 0 with the
   version if known and the line that aliases resolve at send time, and lists no ids.
3. **Given** any input, **When** the command runs, **Then** no program is started and nothing under the person's
   `.claude` folder is opened.

---

### Edge Cases

- The init line has no `model` field: the cell record keeps `model_resolved` empty; no boundary is drawn from an empty
  model (the existing missing-init rules still void such a cell).
- An alias arm's init model outside the alias family (for example `claude-sonnet-5-6` for `opus`): the cell fails with
  `cli.model_swap`.
- Several jobs in flight when the change is seen: every cell answered by the new model is kept and flagged; one
  boundary is written; later answers by the same new model add no second boundary.
- The run already has a pending boundary and another change appears (model C): the second boundary is recorded too;
  consent accepts all pending boundaries.
- A rerun (`factory rerun --cell N`) of an alias arm follows the same rule.
- The package file is very large (hundreds of MB): the scan reads at most a fixed byte limit, in bounded chunks.
- Mock route: an alias model is a label only; no boundary logic is needed because the mock reports the arm's model.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A `cli` factory arm's `model` MAY be exactly one of the aliases `opus`, `sonnet`, `haiku`, recognised by the
  arm parser. Any other model keeps today's handling: a full `claude-` id is pinned as before, and any other text is
  refused before the program starts with `cli.model_invalid` (implementation finding: existing arms and tests plan cli
  arms with placeholder models such as `m`, so planning-time refusal would change their behaviour).
- **FR-002**: The CLI command-line builder MUST accept exactly those three aliases only when the caller allows aliases
  (the factory CLI route); every other non-id stays refused with `cli.model_invalid`, and the studio path keeps
  refusing aliases as today.
- **FR-003**: For an alias arm, the pinned arm (run.json), and therefore the plan hash the consent approves and the
  arm label, MUST carry `"model_alias": "opus"` (the alias name); the `factory plan` text MUST show `model: alias: opus`.
  Fixed-id arms MUST NOT gain the field.
- **FR-004**: Every CLI cell record names the model that answered: `model_served` (MG-3798) already holds the stream's
  system/init `model` (the first assistant message's model when the init line has none). An alias arm's record MUST
  also hold `model_alias` (the alias) and `model_resolved` (the same answering model, empty when absent), so a reader
  never has to know which arms were aliases. Fixed-id records gain no field.
- **FR-005**: For an alias arm, the stream parser MUST check that the init model is in the alias family
  (`claude-<alias>-…`) and that every assistant message's model equals the init model; otherwise the cell fails with
  `cli.model_swap`. For a fixed-id arm the existing check is unchanged.
- **FR-006**: For an alias arm, the run MUST keep the run's current resolved model in the run folder
  (`model-resolved.json`). The first non-empty resolved model sets it. A later cell resolved to a different model MUST
  append a pending boundary {from, to, cell, attempt, at}, flag that cell's record with `model_boundary` {from, to},
  pause the run with `factory.model.resolved_changed` (exit 4) and start no further cell.
- **FR-007**: While a boundary is pending, every `factory run`, `factory rerun` and `factory interleave` start of that
  run folder MUST pause before any send with
  `factory.model.resolved_changed`.
- **FR-008**: `factory consent` on a run with pending boundaries MUST mark them accepted (accepted_at), set the
  current resolved model to the newest boundary's `to`, and record the accepted boundaries in consent.json
  (`model_boundaries_accepted`). Without pending boundaries consent.json is byte-identical to today.
- **FR-009**: Nothing is resent automatically: the flagged cell stays answered; a cell is sent again only by the
  existing `factory rerun`.
- **FR-010**: `factory models [--claude PATH]` MUST report the CLI version and the model ids and aliases found by a
  bounded string scan (at most 512 MiB, read in chunks) of the package file: the given path, else the `claude` program
  found on PATH (a native executable, its versions-folder target, or a JavaScript bundle `cli.js` next to it). It MUST
  NOT start any program, MUST NOT open the person's `.claude` folder, credentials or settings, and MUST NOT contact any
  network. With no readable package it MUST report the version if known and "the CLI resolves aliases at send time".
- **FR-011**: The version is read from the package file name when it lies in a `versions` folder (for example
  `versions/2.1.355`), else from the name of a same-size file in the sibling `../share/claude/versions` folder, else from
  a `package.json` beside a `cli.js` bundle, else "unknown". The likely resolution per alias is the highest version id
  of the family found (dated snapshot ids are listed but not chosen).
- **FR-012**: Fixed-id arms, their labels, plans, consents and attempt records MUST be byte-identical to today.
  Consent, the usage guard, the no-silent-fallback rule and the no-automatic-resend rule are unchanged.
- **FR-013**: The help text and the interface index name the new command and the new codes.
- **FR-014**: The resolved-model comparison spans the whole run folder (`model-resolved.json` persists across
  invocations and reruns); the alias rules apply to `cli` arms only (mock arms keep a free model label).

### Key Entities

- **Alias arm**: a factory arm whose model is `opus`, `sonnet` or `haiku`; pinned with `model_alias`.
- **Resolved model**: the model the CLI reported in a cell's init line.
- **Model boundary**: a record that the resolved model changed at a cell; pending until a new consent accepts it.
- **Model catalogue report**: the version, ids and per-alias newest ids found in the package file.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: An alias arm plans, is approved and sends over the planted fake, and 100% of its cell records name the
  model that answered.
- **SC-002**: In the planted change test, 0 cells start after the change until a new consent, and 0 cells are resent.
- **SC-003**: The model list over the planted package shows every planted id and starts 0 programs.
- **SC-004**: Every existing factory, cli_send, cli_args, cli_usage, mg3769 and mg3773 test passes unchanged.

## Assumptions

- The Claude Code CLI accepts `--model opus` (documented alias) and reports the resolved full id in its init line; the
  newest Opus is what the alias resolves to on 2.1.355 (claude-opus-5-6, research and the lead).
- The package scan is a best-effort hint: the CLI's own resolution at send time is authoritative, and the record of
  each cell is the evidence.
- A change of CLI version is already refused: the arm pins `cli_version`, the host refuses another program version
  (`factory.cli_version`) and the consent records the version, so a CLI update means a new arm file (an edit of the
  arm, no code change) and a new plan; this feature adds the model rule for a change under the same CLI version.
- Tests use the planted fake Claude and planted package files only; no real CLI or provider is run.
