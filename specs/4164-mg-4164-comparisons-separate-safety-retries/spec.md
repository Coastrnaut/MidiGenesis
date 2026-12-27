# Feature Specification: Answers after a safety stop are their own group in comparisons of arms

**Feature Branch**: `feat/mg-4164-safety-retries-group`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Ledger MG-4164: "Comparisons between arms report answers after a safety stop as their own group". MG-4119 marks
and counts such answers, but the comparison and report code does not use the mark yet. Research's ruling of 2026-12-22:
such an answer is neither a miss nor a normal answer. AC-1: every comparison and report of arms shows the group with its
number and gives the main figures with and without it [planted: silently pooled]. AC-2: a set without such answers gives the
same bytes as today. AC-3: older records decided by their stream are included. AC-4: frozen analyses keep their method; a
new one gets a new entry. Scope confirmed by the lead (2026-12-22): see "What counts as a comparison or report of arms".

## Background

MG-4119 names Claude's safety stops in the factory. When Claude Code stops an answer for safety and then tries again by
itself, the second try may bring a song. Such a cell carries a `safety_stop` block in its attempt record, `safety_stop: true`
in its bench part, and the run's status counts it once as `safety_stopped`. A song from the second try that the person
accepts with `factory accept-retry` counts as replied. Older records, written before MG-4119, have no block; the stop can only
be read from the attempt's stream (`stream.jsonl`).

Research ruled on 2026-12-22 that such an answer is neither a miss nor a normal answer, so a comparison of arms must show
it as its own group and give its main figures both with and without the group. Today nothing does: the exported cells list
of a run and its check count such a cell as an ordinary `done`, and the evidence tool's backend check counts it as an
ordinary cell.

## What counts as a comparison or report of arms

A factory run is one arm (one arm label and one pool; runs never pool). In this feature "every comparison and report of
arms" means exactly these product outputs (lead, 2026-12-22):

1. `factory cells --run DIR`, the exported cells list of a run (one line per planned cell).
2. `factory cells --check FILE`, the summary of such a list. One file is one arm; a file that joins the lists of several runs
   of one arm is summarised as one arm. Comparing arms means comparing these summaries.
3. `mg_evidence backend-check`, the check of an analysis plan over cell records, which groups cells into units per arm.

Research's own analysis scripts are outside this feature. They read the counts of item 2 (and the marks of item 1).

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended, conservative and reversible default (lead decision), unless it is marked as
the lead's.

- Q: Which comparisons and reports are meant? → A: The three outputs listed above; research's scripts are not (lead).
- Q: What happens to an older record whose stream is missing or cannot be read? → A: It counts as "unknown", shown as a group
  of its own, never as a normal answer (lead).
- Q: Should the backend check refuse a unit that mixes answers after a safety stop with normal cells, or only list the numbers?
  → A: Refuse unless the unit says that it includes them on purpose (FR-008); a list alone could still be overlooked, and the
  declaration keeps a deliberate pooled analysis possible.
- Q: Do the figures "without the group" also leave out the unknown cells? → A: Yes; `without_groups` counts only lines in
  neither group (FR-005), so an unknown cell is never taken as a normal answer.
- Q: How much of a stream is read, and what if it is too large? → A: At most the 64 MiB that MG-4119's reader takes; a larger
  stream counts as unreadable, so the line is `safety_stop_unknown` (FR-002).
- Q: Does `factory status` change? → A: No. It already counts `safety_stopped` and names the group in its note (MG-4119);
  this feature changes only the three outputs listed above.
- Q: Which cells are in each group, for a reader who wants to look at them (research, relayed by the lead)? → A: With
  `--json`, `factory cells --check` also lists the cell numbers of each group, in file order; the length of each list equals
  its printed count (FR-013). Without `--json` the output stays as planned (counts only). A file is one run, or the joined
  runs of one arm; a cells line names no run, so in a joined file a cell number can appear once per run.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The summary of a run shows the group (Priority: P1)

A researcher exports the cells list of each arm's run and checks each list. The summary of an arm names how many answers
came after a safety stop and gives the done, stopped and refused counts with the group and without it, so the arms can be
compared both ways.

**Why this priority**: This is the reading that research's comparisons use; without it such answers are silently pooled with
normal answers.

**Independent Test**: A planted run folder with two normal answers, one answer after a safety stop and one refusal; export and
check it.

**Acceptance Scenarios**:

1. **Given** a run whose cell 3 holds an answer after a safety stop, **When** the person exports its cells list, **Then** the
   line of cell 3 names the group `answered_after_safety_stop`, and the lines of the other cells look as today.
2. **Given** that cells list, **When** the person checks it, **Then** the summary names the group with its number (1) and gives
   the state counts with the group (done 3) and without it (done 2), and the total of lines with and without it.
   With `--json` it also lists cell 3 as the one answered after a safety stop; each list is as long as its count.
3. **Given** a planted cells list in which the group's line is pooled as an ordinary done line (the group mark removed),
   **When** the test compares it with the marked list, **Then** the test sees that the planted list is pooled: its summary has
   no group, and the test fails it.

---

### User Story 2 - Old records are decided by their stream (Priority: P1)

A researcher compares an arm that ran before MG-4119 with one that ran after it. The old run's records carry no mark; the
export reads each answer's stream and marks the answers that came after a safety stop in the same way.

**Why this priority**: Without it, the old arm looks cleaner than the new one only because its records are older.

**Independent Test**: A planted old record (no block, no bench mark) whose stream holds Claude Code's retry line after a safety
stop and then an answer; a second one whose stream is missing.

**Acceptance Scenarios**:

1. **Given** an old answer whose stream shows a safety stop followed by an answer, **When** the cells list is exported, **Then**
   its line names the group `answered_after_safety_stop`.
2. **Given** an old answer of the Claude Code route whose stream is missing or cannot be read, **When** the cells list is
   exported, **Then** its line names the group `safety_stop_unknown`, and the check shows that group with its number, apart
   from both the normal answers and the answers after a safety stop.
3. **Given** an old answer whose stream shows no safety stop, **When** the list is exported, **Then** its line is as today.

---

### User Story 3 - The backend check never pools the group silently (Priority: P2)

A researcher plans an analysis over cell records with `mg_evidence backend-check`. When cells after a safety stop are in a
unit together with normal cells, the check refuses unless the unit says that it includes them on purpose, and its report lists
the group per unit.

**Why this priority**: The backend check is the one product check of an analysis plan; it must not let the group disappear.

**Independent Test**: Planted cell records and plans: one unit with only normal cells, one that mixes the group without
saying so, one that mixes it and says so.

**Acceptance Scenarios**:

1. **Given** a unit that holds an answer after a safety stop and normal answers and does not say so, **When** the check runs,
   **Then** it fails with `backend_check.safety_pooled`, naming the unit and the number of such cells.
2. **Given** the same unit with the declaration that it includes the group, **When** the check runs, **Then** it passes and the
   report lists, for that unit, the number of cells after a safety stop and of unknown cells, and that it included them.
3. **Given** cell records and a plan without any group mark, **When** the check runs, **Then** its report and its output are
   byte for byte what they are today.

### Edge Cases

- A cell answered after a safety stop whose song a person accepted with `factory accept-retry` (MG-4119 FR-016) is in the
  group; its bench state stays as the runner wrote it.
- A held `safety_retried` cell that no person accepted is no answer: it stays in `stopped` and is not in the group.
- A cell refused by Claude's safety check (`cli.safety_stop`, no answer) is a refusal as today and not in the group.
- A cell that is not run, an attempt that failed before any answer, and a refusal are never read for a stream and never
  `safety_stop_unknown`.
- Cells of the API route are decided by their record only: they have no Claude Code stream and are never `safety_stop_unknown`.
- A cells list with no line of either group gives today's summary bytes.
- A cells list whose only lines are in the group gives counts without the group of zero, never a division or a missing field.
- A group mark with any other value in a cells list or a cell record is refused with the existing incomplete-line or field
  error, naming the line.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `factory cells --run DIR` MUST add the field `group` to the line of a cell whose last attempt holds an answer
  after a safety stop, with the value `answered_after_safety_stop`. An answer is an attempt whose bench state is done, or a
  `safety_retried` attempt with a valid acceptance (the `factory accept-retry` file whose sha256 matches the reply, as MG-4119
  reads it). A cell is in this group when its record holds the MG-4119 `safety_stop`
  block or its bench part says `safety_stop: true`.
- **FR-002**: For an answer whose record has neither mark, in a run whose arm uses the Claude Code route (the route in the
  run's plan, so that old lines without a bench part are covered too), the export MUST read the attempt's stream and decide as
  MG-4119 does for the rerun guard: a safety stop, the safety system event or a retry line after a stop, while no other model
  answered, puts it in `answered_after_safety_stop`. When the stream is missing, empty, cannot be read or is larger than
  64 MiB, the line MUST get `group: safety_stop_unknown`; it is never taken as a normal answer.
- **FR-003**: Every other line of the export MUST stay byte for byte as today; no field is added with an empty value.
- **FR-004**: `factory cells --check FILE` MUST accept the field `group` with exactly the two values of FR-001 and FR-002 and
  refuse any other value with `factory.cell_incomplete`, naming the line and the field.
- **FR-005**: When at least one line of the file has a group, the summary MUST add a `groups` object with the number of lines
  in each group (`answered_after_safety_stop`, `safety_stop_unknown`, both always present then), and a `without_groups`
  object with `lines`, `old` and the state counts (done, stopped, refused, not_run), counted over the lines that are in neither
  group. The existing `lines`, `old` and `states` keep their meaning: with the groups.
- **FR-006**: When no line has a group, the summary MUST be byte for byte today's summary, with or without `--json`.
- **FR-013**: With `--json`, and when at least one line has a group, the `groups` object MUST also hold the lists
  `answered_after_safety_stop_cells` and `safety_stop_unknown_cells`: the cell numbers of the lines of each group, in file
  order. The length of each list MUST equal the count of its group. Without `--json` these lists are not printed. `--json`
  with `--run` changes nothing: the export is JSON lines already.
- **FR-007**: The MG-1221 cell record MUST accept an optional field `safety_stop_group` with the value
  `answered_after_safety_stop` or `safety_stop_unknown` (the words of the cells line); any other value is refused with
  `backend_fields.safety_stop_group`, naming the line.
- **FR-008**: `mg_evidence backend-check` MUST fail a unit that holds cells with `safety_stop_group` together with cells
  without it, with `backend_check.safety_pooled` naming the unit and the number of cells of each group, unless the unit says
  `"safety_stop_group": "included"`. A unit made only of group cells, or only of cells without it, passes this rule. The rule
  is checked for every unit after its existing rules, also for a unit that already has a `pooled` defect.
- **FR-009**: When any cell record has `safety_stop_group`, the report MUST add a `safety_stop_groups` object with, per unit
  name, `answered_after_safety_stop`, `safety_stop_unknown` (its numbers of such cells) and `included` (true or false), and
  `counts` MUST add `answered_after_safety_stop` and `safety_stop_unknown`, the totals over all cell records. Without such a field in any cell record, the report and the printed line MUST be byte for byte today's.
- **FR-010**: A plan's unit field `safety_stop_group` MUST accept only `included`; another value is refused with
  `backend_check.plan`.
- **FR-011**: No frozen analysis, registered experiment entry or its method changes. An analysis that uses the groups is a new
  entry of its own, outside this feature.
- **FR-012**: The export reads only the run folder (records and streams); none of the three outputs prints request, reply,
  system or stream text, starts a program, reads credentials or contacts a provider.

### Key Entities

- **Group mark of a cells line** (`group`): `answered_after_safety_stop` or `safety_stop_unknown`; absent for every other line.
- **Summary groups** (`groups`, `without_groups`): the group counts and the figures without the groups, present only when a
  group exists.
- **Group mark of a cell record** (`safety_stop_group`): `answered_after_safety_stop` or `safety_stop_unknown`, optional.
- **Unit declaration** (`safety_stop_group: included`): the unit includes the group on purpose.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted run of User Story 1, the check names 1 answer after a safety stop, done 3 with the group and done 2
  without it; the planted pooled list (mark removed) shows no group, and the test tells the two apart.
- **SC-002**: On a planted run without any safety stop, the export and the check give the same bytes as before the change; on the
  planted cells list of `cli.factory_cells` the check does, with and without `--json`. The tests compare the whole text, not a
  sha256. The expected export lines are built from the run's own records with the five fields a line had before; the expected
  replies of the check are written in the tests.
- **SC-003**: The planted old record with a stop in its stream is in the group; the one with a missing stream is counted as
  unknown, in 2 of 2 cases.
- **SC-006**: With `--json`, on every planted list with groups, the length of each list of cell numbers equals its count,
  and the listed numbers are exactly the planted cells of that group, in file order.
- **SC-004**: The backend check fails the undeclared mixed unit with `backend_check.safety_pooled`, passes the declared one with
  the counts listed, and gives today's bytes on today's fixtures.
- **SC-005**: No test reads a real run, starts Claude Code or makes a send.

## Assumptions

- A run's cells list is one arm, because a run is one arm label and one pool (MG-3656); no arm label is added to its lines.
- The `safety_stop_group` mark of the MG-1221 cell record is written by whoever builds those records from a factory export
  (research's scripts); this feature only reads it.
- Reading the stream follows MG-4119's stream reader; this feature adds no new reading of Claude Code's output.
- The group mark names a cell's last attempt, as the rest of the cells list does.
