# Feature Specification: mg_order reads start labels (CR-08)

**Feature Branch**: `round8/specs-batch3` (spec folder `specs/1143-mg-1143-mg-order-reads-start-labels-cr-08`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1143 (allocated in 155f0642d from the engineering allocation draft; priority P1; kind new; batch S3; no
research table row). Scope as drafted: "mg_order takes each id's start label (PRE/WIN/X06/T6/after paid window) from the
backlog view and never offers a graph-closed id whose label is blocked as recordable. Steer §6 'Proposed'." Acceptance
as drafted: `governance.mg_order_start_labels`: planted graph-closed X06 and T6 ids are absent from the recordable list
and listed with their label; a PRE id with closed graph is offered; exit 0. Predecessor: the CR-19 backlog view
(`mg_ledger backlog`, merged as chore/cr19-living-backlog). Context: steer.md §6 "Effective order (graph plus start
labels; no divergence notes)" lists the order PRE closers, then WIN ids after the paid window, then the X06 chain, then
T6 ids, and proposes that the order tool read these start labels so that the dependency graph alone never makes an id
look ready to record. Today `mg_ledger` decides readiness from predecessors and enforced later-id edges only (the
`ORDER` finding of `mg_ledger premerge`); no command reads a start label.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where do the start labels live and in what format? → A: One tab-separated file
  `docs/lab/engineering/backlog/start-labels.tsv`, UTF-8, header line `id<TAB>label<TAB>reason`, one row per open id; the
  backlog view reads it, and nothing else in the repository copies the labels.
- Q: In what form is the recordable list printed? → A: Plain text in three sections (open labels used, recordable,
  held; a fourth "graph open" section was added at plan time for story 1 scenario 4), one id per line sorted by id number, held lines as `MG-NNNN<TAB>label<TAB>reason`; a `--json` option prints the
  same content as JSON. The exit code is 0 unless a label row is refused.
- Q: Can one id be opened ahead of its label (for example an X06 id released early by the owner)? → A: No per-id override
  in the command; the lead changes that id's label row in a reviewed commit (with the owner decision in the reason), so
  every opening is in history.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and the PM, who pick the next ids to merge, gate and record, and who must never be
told that an id is recordable when its start condition (paid window closed, X06 closeout, T6 release) has not happened.

### User Story 1 - The recordable list leaves out ids whose start label is blocked (Priority: P1)

The lead asks the backlog view for the recordable list. An id appears there only when its dependency graph is closed
(every predecessor and every enforced later-id predecessor has passed) and its start label is open. A graph-closed id
whose label is blocked (for example X06 or T6 before those points) is not offered; it is listed in a separate "held by
start label" section with its label.

**Why this priority**: steer §6 "Proposed"; without it the graph alone offers X06 and T6 ids as ready.

**Independent Test**: on a planted ledger and label file, a graph-closed X06 id and a graph-closed T6 id are absent
from the recordable list and present under "held by start label" with their labels; a graph-closed PRE id is offered.

**Acceptance Scenarios**:

1. **Given** a planted graph-closed id labelled X06 while X06 is not open, **When** the recordable list is produced,
   **Then** the id is absent from it and listed as held with label X06.
2. **Given** a planted graph-closed id labelled T6 while T6 is not open, **Then** it is held with label T6.
3. **Given** a planted graph-closed id labelled PRE, **Then** it is offered as recordable.
4. **Given** an id labelled PRE whose graph is not closed, **Then** it is not offered (the graph still decides first)
   and is listed with the predecessor that is open.

---

### User Story 2 - Labels come from one place and are checked (Priority: P1)

Each open id's start label is read from the backlog's start-label source, never typed into the order output by hand.
The label vocabulary is fixed (PRE, WIN, X06, T6, AFTER-PAID-WINDOW). An unknown label, a duplicate label for one id or
a label for an id not in the ledger is reported as an error.

**Why this priority**: a mistyped or missing label must not silently open an id.

**Independent Test**: planted label sources with an unknown label, a duplicate and an id not in the ledger each make the
command exit non-zero and name the row.

**Acceptance Scenarios**:

1. **Given** a label row with the value "X6", **Then** the command refuses and names the row and the value.
2. **Given** two label rows for one id, **Then** it refuses and names the id.
3. **Given** an open id with no label row, **Then** the id is held as "unlabelled" and never offered.

---

### User Story 3 - Which labels are open is stated per run (Priority: P2)

The lead states which labels are open for the run (default: PRE only). The output names the open labels it used, so a
reader can see why an id was held or offered.

**Why this priority**: the open labels change over the window (paid window close, X06 closeout, T6 release).

**Independent Test**: the same planted inputs with X06 opened offer the X06 id and still hold the T6 id; the output
header names the open labels.

**Acceptance Scenarios**:

1. **Given** no open-label option, **Then** only PRE is open and the header says so.
2. **Given** the open labels PRE and X06, **Then** the X06 id is offered and the T6 id is held.

### Edge Cases

- An id that has already passed is not listed at all (it is recorded, not recordable).
- A label for a passed id is ignored without error.
- A soft later-id edge that is not enforced (deadlock rule) is treated as today; this feature does not change graph
  closure.
- An empty label source holds every open id as "unlabelled".
- The command is read-only: it never writes the ledger, the backlog view or the label source, and makes no network
  connection.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The backlog view MUST offer a recordable list (`mg_ledger backlog --recordable`) whose entries are the
  open ids with a closed dependency graph (as decided by today's predecessor and enforced later-id rules) and an open
  start label.
- **FR-002**: A graph-closed id whose start label is not open MUST be left out of the recordable list and MUST be listed
  in a "held by start label" section with its label.
- **FR-003**: Start labels MUST be read from one versioned file, `docs/lab/engineering/backlog/start-labels.tsv`
  (header `id<TAB>label<TAB>reason`, one row per open id); the label vocabulary MUST be exactly PRE, WIN, X06, T6 and AFTER-PAID-WINDOW.
- **FR-004**: An unknown label, a duplicate id or a label row for an id not in the ledger MUST make the command exit
  1 naming the row (line number and value) with nothing printed on stdout; an open id with no label MUST be held as
  "unlabelled" (not an error). A usage error (for example an unknown `--open-labels` value or `--recordable` combined
  with `--state`, `--write` or `--check`) MUST exit 2. Exit 0 means the lists were printed.
- **FR-005**: The open labels MUST be given per run (`--open-labels LIST`, a comma-separated list of values from the
  FR-003 vocabulary, exact case; default PRE) and named in the output header.
- **FR-006**: The command MUST be read-only and deterministic: the same inputs give byte-equal output.
- **FR-007**: `governance.mg_order_start_labels` MUST run on planted fixtures (graph-closed X06, T6 and PRE ids, a PRE id
  with an open predecessor, an unknown label, a duplicate, a row for an id not in the ledger, an unlabelled id, and the
  same inputs run with `--open-labels PRE,X06`) and on the real label file (which must not be refused), and exit 0 only
  when every case behaves as stated above.
- **FR-008**: Output MUST be plain text in four sections (open labels, recordable, held, graph open), sorted by id
  number, held lines carrying label and reason and graph-open lines carrying the first open predecessor (story 1,
  scenario 4); `--json` MUST print the same content as JSON. The command MUST have no per-id override
  that opens a held id.

### Key Entities

- **Start label**: one of PRE, WIN, X06, T6, AFTER-PAID-WINDOW, per open id, with a reason.
- **Recordable list**: open ids with closed graph and open label.
- **Held list**: graph-closed ids held by a blocked or missing label, with the label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted fixture, 0 graph-closed X06 or T6 ids appear in the recordable list while those labels are
  closed, and 100% of them appear in the held list with their label.
- **SC-002**: The planted graph-closed PRE id is offered in 100% of runs.
- **SC-003**: 100% of planted label errors (unknown, duplicate, unknown id) are refused with the row named.
- **SC-004**: Two runs on the same inputs give byte-equal output.

## Assumptions

- "mg_order" in steer §6 means the order and readiness answer the lead reads from the ledger tooling; the backlog view
  (`mg_ledger backlog`, CR-19) is its home, as steer asks ("through the backlog view").
- Graph closure keeps today's rules (predecessors plus enforced later-id edges, MG-1001); only the label filter is new.
- Writing the real label rows for the open ids is part of this feature's data, reviewed by the lead; the coverage
  index's free-text start_label column (source ids, not MG ids) is not reused as the label source.
- The premerge `ORDER` finding is unchanged; whether premerge should also refuse a held id is left to a later change.
