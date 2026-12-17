# Feature Specification: Arm driver for experiment arms (MG-3651)

**Feature Branch**: `feat/mg-3651-factory-batch`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3651 Arm driver for experiment arms. Owner decision 193 (eng-r7 assessment p5: Music
drives arms with private scripts). AC-1 one command runs a declared arm (a list of titles or steps with one plan
template, lane set and settings) end to end, resumable, with per-item records written before display. AC-2 it merges
per-run coverage receipts into the arm receipt and reads INCOMPLETE until every eligible lane and item is accounted for.
AC-3 arms never pool (CLI vs API, sheet versions, prototypes are separate arms with their identity recorded). AC-4 QUIET
and pressure waits, budgets and no automatic resend hold. AC-5 tests on dev fixtures with a two-item arm and an
interrupted resume."

## Meaning of "arm" (mapping)

The ledger acceptance of MG-3651 (owner decision 193) governs, as the round 8 review confirmed. Here an **arm** is one
declared group of experiment runs that share one plan template, one lane set, one set of settings and one identity, and
whose results are read together. The song factory proposal (eng-song-factory-proposal.md, decision 195) also says "arm"
for the pair route x prompt sheet of generated songs; that pair is the **factory arm label** and belongs to MG-3656. The
two meet in one place only: an experiment arm's identity names where its material came from (route, sheet version,
prototype), so songs from two factory arm labels are always two experiment arms here.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: Does a `started` item continue on its own when the arm is run again, or only with `--rerun`? → A: It continues in
  its own workspace through the experiment's own resume; that is safe because experiment arms are offline and send
  nothing (FR-008, FR-011). `--rerun` is only for a finished or failed item and always makes a new attempt (FR-009).
- Q: What counts as a declared lane being "accounted for"? → A: The lane appears in some group's MG-3647 accounting as
  `tested`, `untested: <outcome>: <reason>` or `not eligible`; `missing` or absent from every group is not accounted
  (FR-006).
- Q: Does the item cap count items already finished by an earlier run? → A: No: it counts items started in this
  invocation, so a resumed arm with cap 1 runs one more item (FR-010).
- Q: Which receipt does a `--rerun` item contribute? → A: Its latest finished attempt only; earlier attempts stay on disk
  and are listed in the item record (FR-009).
- Q: Does an INCOMPLETE arm receipt change any score or verdict? → A: No; like MG-3647 it is evidence only, and it sets
  only the exit code of the arm command (FR-013).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Run a declared arm end to end with one command (Priority: P1)

A music operator has a list of titles (or of steps on one title: lanes, sections) to put through the same experiment.
Today a private script loops over them. With this feature the operator writes one arm declaration (identity, one plan
template, the items, the eligible lanes and the settings) and runs one command. Each item runs as an ordinary experiment
in its own workspace folder; before anything is shown, the item's record is written. At the end the command prints one
line per item and the arm receipt's summary.

**Why this priority**: It replaces the private scripts (decision 193) and is the base the other stories need.

**Independent Test**: Declare a two-item arm on the funk-002 dev fixture (item 1 BASS, item 2 CLAV, lead CLAV), run the
command and check two finished item records, two experiment workspaces and an arm receipt.

**Acceptance Scenarios**:

1. **Given** a valid two-item declaration and an empty workspace, **When** the operator runs the arm, **Then** both
   items run, each item folder holds its experiment workspace and an item record with state `finished`, the result's
   stop reason and the receipt's sha256, and the command exits 0.
2. **Given** an item record is written, **When** the command prints that item's line, **Then** the record already exists
   on disk with the same content the line reports (records before display).
3. **Given** a declaration with an unknown field, a duplicate item id or an item override that changes the identity,
   **When** the operator runs it, **Then** nothing runs and the command names the problem (exit 2).

---

### User Story 2 - The arm receipt says whether the arm is complete (Priority: P1)

The operator wants one answer: did the arm test every eligible lane on every item? The arm receipt merges the items'
coverage receipts (MG-3647) per parent chart and lead, lists every item's state, and reads COMPLETE only when every item
is finished, every merged group is COMPLETE and every declared eligible lane is tested or accounted for with a reason.

**Why this priority**: Without it an arm with an untested lead or a missing item looks finished (the Codex steer lesson
behind MG-3647).

**Independent Test**: After item 1 only, the arm receipt is INCOMPLETE and names item 2 as pending; after both, the
single-lane receipts merge and the receipt is COMPLETE when both lanes were tested.

**Acceptance Scenarios**:

1. **Given** one of two items finished, **When** the receipt is read (`--status`), **Then** it says INCOMPLETE and lists
   the other item as `pending`.
2. **Given** both items finished with single-lane receipts of one parent and lead, **When** the receipt is built,
   **Then** the groups merge with the MG-3647 merge rule and the status follows it.
3. **Given** a declared eligible lane that no item's receipt names, **When** the receipt is built, **Then** that lane is
   listed as `missing` and the status is INCOMPLETE.

---

### User Story 3 - Arms never pool (Priority: P1)

Results of material made through the CLI and through the API, with two prompt-sheet versions or two prototypes, must
never be read as one arm. The identity is part of the declaration, hashed into the arm label and pinned in the workspace.

**Independent Test**: Re-run the same workspace with a declaration whose identity differs: refused `arm.mixed`. Merge
two arm receipts with different labels: refused `arm.mixed`.

**Acceptance Scenarios**:

1. **Given** a workspace started by declaration A, **When** the operator runs declaration B (other identity or any other
   change) in it, **Then** nothing runs and the refusal is `arm.mixed`.
2. **Given** two arm receipts with different arm labels, **When** the operator asks to merge them, **Then** it is refused
   `arm.mixed`.

---

### User Story 4 - Interrupted arms resume; QUIET, pressure and budgets hold (Priority: P2)

A run is stopped (QUIET appears, the operator presses Ctrl+C, the machine restarts). The operator runs the same command
again; finished items are skipped and the arm goes on from the first unfinished item. An unfinished item continues in its
own experiment workspace through the experiment's own resume. Experiment arms are offline and never send to a provider,
so nothing is ever resent.

**Independent Test**: Run with an item cap of 1 (stops after item 1, status `cap`), then run again without the cap: item
1 is not run again (its workspace and record are unchanged) and item 2 runs. Plant a started-but-unfinished item record:
the resume continues it in its own workspace and finishes it.

**Acceptance Scenarios**:

1. **Given** QUIET exists, **When** the arm would start an item, **Then** it stops at once with stop reason `QUIET`, and
   a later run resumes.
2. **Given** CPU, memory or disk pressure, **When** the arm would start an item, **Then** it waits up to `max_wait`
   seconds and then stops with the named pressure, resumable.
3. **Given** an item cap N, **When** N items have run in this invocation, **Then** the arm stops with stop reason `cap`.
4. **Given** `--rerun ITEM` on a finished item, **When** run, **Then** a new attempt folder is made beside the old one,
   which is kept, and the item record names both attempts.

### Edge Cases

- An item whose experiment raises an error: the item is `failed` with the reason, the arm goes on with the next item, and
  the receipt is INCOMPLETE (a failed item is not accounted for).
- An item whose experiment stops early (budget, pressure, QUIET): the item stays `started` with that stop reason; the arm
  stops when the stop is QUIET or pressure, else goes on.
- A workspace folder that is not empty and has no arm pin: refused.
- `--status` on a workspace with no arm: refused.
- Items of two parent charts: two groups in the receipt, each merged on its own.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command (`midigenesis experiment arm ARM.json --workspace DIR`) runs a declared arm end to end.
- **FR-002**: A declaration (`mg.experiment.arm/1`) holds: `identity` (route `offline`, `cli` or `api`; sheet version;
  prototype; optional note; optional call settings of the material, owner decision 200 parity rows 52, 57 and 60:
  `model` (`claude-...`), `effort` (low..max), `output_ceiling` (1..128000, the CLAUDE_CODE_MAX_OUTPUT_TOKENS the cells
  were made with) and `wall_limit_s` (1..86400, the per-call time limit)), `template` (one `mg.experiment/1` plan), `items` (1..256, each an id, an optional title and
  plan overrides of the reference keys `source`, `midi`, `lane`, `section`, `lead`, `lead_section` and of `choices`),
  `lanes` (the eligible lane names, may be empty) and `settings` (`workers`, `seconds`, `max_wait`, `cap`). Unknown
  fields, duplicate ids and bad values are refused before anything runs (exit 2).
- **FR-014** (parity rows 52, 57, 60): The call settings are part of the identity, so material made with another output
  ceiling, time limit, model or effort is another arm (`arm.mixed` on a run or merge), and every attempt record copies
  them (`call`).
- **FR-003**: The arm label is the sha256 of the canonical identity; the declaration sha256 and the label are pinned in
  the workspace on the first run. A later run whose declaration differs in any byte is refused `arm.mixed`.
- **FR-004**: Each item runs as one experiment in `items/<id>/run-<attempt>` with the plan template plus that item's
  overrides.
- **FR-005**: Before an item starts, its record (`items/<id>/item.json`: id, title, attempt, state `started`, time, plan
  sha256) is written atomically; when it ends, the record is rewritten with the state (`finished` or `failed`), the
  stop reason, the result's sha256 and the coverage receipt's sha256, before its line is printed.
- **FR-006**: The arm receipt (`mg.experiment.arm_receipt/1`, written to `arm-receipt.json` and printed as one summary
  line) holds the arm label, every item's state, one merged MG-3647 receipt per (parent chart, lead) group, the lane
  accounting of the declared lanes, and the status. COMPLETE only when every item is `finished`, every group receipt is
  COMPLETE and every declared lane is tested or accounted for in some group; otherwise INCOMPLETE.
- **FR-007**: Receipts of two arms (for example two workspaces of one arm run on two machines) are merged only when their
  labels match; otherwise refused `arm.mixed`. A same-label merge lists the items of both, prefixed by the workspace
  name, and recomputes the groups, lane accounting and status by FR-006.
- **FR-008**: Resume: a run over an existing workspace skips `finished` items and continues `started` items in their
  own workspace through the experiment's own resume; `pending` items run in order.
- **FR-009**: `--rerun ITEM` makes attempt n+1 of a finished or failed item in a new folder and keeps attempt n; it is
  the only way an item runs twice.
- **FR-010**: Before each item: QUIET stops the arm at once (stop reason `QUIET`); CPU, memory or disk pressure waits at
  most `max_wait` seconds, then stops with the pressure named. The per-item time and worker budget is the plan's (or the
  settings'); the cap stops the arm after `cap` items in one invocation (stop reason `cap`).
- **FR-011**: Experiment arms make no provider call; the identity's route only names where the material came from.
  Nothing is sent, so nothing can be resent.
- **FR-012**: `--status` prints the arm receipt of the workspace without running anything.
- **FR-013**: The arm's stop reason is one of `done` (no item left to start), `QUIET`, `CPU pressure`, `memory
  pressure`, `low disk space` or `cap`. Exit codes: 0 when every item is finished, 3 when the arm stopped early or an
  item is unfinished or failed, 2 on a refusal.

### Key Entities

- **Arm declaration** (`mg.experiment.arm/1`): identity, template, items, lanes, settings.
- **Arm pin** (`arm.json` in the workspace): declaration sha256, arm label, identity.
- **Item record** (`items/<id>/item.json`): id, title, attempts with state, stop reason, hashes.
- **Arm receipt** (`mg.experiment.arm_receipt/1`): label, items, groups (merged coverage receipts), lane accounting,
  status, summary.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A two-item arm on the dev fixture runs end to end with one command and leaves two finished item records and
  one arm receipt.
- **SC-002**: After an interruption, a second run runs 0 finished items again and finishes the rest.
- **SC-003**: 100% of mixed-identity attempts (run or merge) are refused before any item runs.
- **SC-004**: The receipt reads INCOMPLETE in every planted case with a pending, started or failed item or a missing
  declared lane, and COMPLETE only when none is left.
- **SC-005**: With QUIET present, 0 items start.

## Assumptions

- Items run one at a time; parallel work happens inside an item (the experiment's workers).
- The arm reuses experiment.py's run, coverage.py's receipt and merge, and the shared QUIET and pressure checks.
- Arms with provider sends belong to the song factory runner (MG-3656), not here.
- The receipt is evidence only: it changes no score, verdict or ranking (as MG-3647).
