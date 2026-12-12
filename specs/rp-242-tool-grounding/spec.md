# Feature Specification: Tool grounding and plan-only versus tool-use (RP-242)

**Feature Directory**: `specs/rp-242-tool-grounding`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Research ledger RP-242 (P3, kind research). Question (verbatim): "Does giving models musical tools (tool
calls, injected facts, tool subsets, loop limits) change outcomes versus plan-only work, and how often are tools
actually called?" Further analysis named by the ledger: count tool calls per cell on recorded runs, re-read RQ05 and the
plan-only windows against run evidence, and design a wrong-fact tool study. Findings table:
`docs/lab/paper/findings/RP-242.tsv` (40 rows). Acceptance (verbatim): "Every row of the findings table has a rationale
and a reopen_if; the named analysis is done or an owner ruling is recorded; every row ends closed (information only,
kept), proposed (new MG ask to engineering, with evidence) or reopened". Brief: `docs/lab/idea-inventory/rp-analysis-brief.md` v2 (1ea28e78b, owner 2026-12-12: outcomes in
`docs/lab/paper/findings/RP-242-outcomes.tsv`, distilled rules in `docs/lab/paper/rules/RP-242-tool-grounding.md`).

## Context

The findings table gathers 40 research and information-only rows about tool use by models in MidiGenesis: whether a
tools arm used tools, the MG-375 plan-only versus tool-use study, the blocked RQ05 tool-grounded diagnosis arm, the
RC1 claude-tools arm and its loop limit, tool subsets per role, literature on tool traces and wrong tool facts, and
Codex and engineering asks that call these research measurements. This record reads the recorded evidence, gives each
row one outcome with evidence, and writes a short study design for the wrong-fact question.

**Terms used in this spec**

- **Findings row**: one line of `docs/lab/paper/findings/RP-242.tsv`, addressed by its `row_key`.
- **Outcome**: one of `closed` (information only, kept; evidence settles it), `proposed` (a new MG ask to engineering
  with file:line, change and acceptance test), `reopened` (a recorded result contradicts the current text or claim),
  `owner` (needs an owner ruling or a paid run; the note states the exact question).
- **Recorded result**: a committed record in the repository or in `C:/GIT/MidiGenesis-out` (holdout excluded), read only.
- **Tools offered / tools used**: an arm offers tools when its requests carry tool definitions; a cell used tools when
  its record shows one or more tool calls.
- **Tool-call count per cell**: the `tool_calls` value (or equivalent count) in a recorded cell record.
- **Cell ended ok**: a recorded cell whose status is not failed and that has no error code; it means the plan was
  accepted (compiled), a process fact, never a musical-quality result.
- **Wrong-fact cell**: a study cell where a tool returns a planted false musical fact.

## Scope after the split (research lead, 2026-12-12 ~12:30 EST)

main's research ledger split RP-242 (now "superseded") into three child items with field parent "RP-242". This
folder serves them; every FR and task names the child it serves. Ledger status is recorded by the coordinator, not here.

- **RP-340** (action rule): how tools-on versus tools-off studies are designed and reported. Acceptance: every
  tools-arm result shows the share of cells calling at least one tool; analysis by offered arm; tool access is the only
  change; wrong-fact cells included; loop-limit default decided by a frozen paired rule. Rows 1-6, 9, 12-14.
- **RP-341** (action study): does grounding diagnosis in executable musical tools reduce unsupported diagnoses?
  Acceptance: a seeded-fault harness with no-tools, supplied-facts and tool-call arms scored against an answer key;
  real-run tool choice compared with mock coverage before any full-song claim. Rows 7, 10, 11, 17-31.
- **RP-342** (action study): can failures in tool traces be attributed to stage and role reliably? Acceptance: coded
  categories by two labellers with agreement, codes checked against causes, failed tasks replayable from the causing
  step. Rows 8, 15, 16.
- Rows 32-40 (Codex wave records and one reread list) were dropped by the split as information only; they still get
  an outcome line here so the findings table stays fully addressed: `closed` with the cited permitted file as evidence
  when that file settles it, otherwise `closed` with the note "dropped by the split, information only".

## Clarifications

### Session 2026-12-12

Autonomous run (brief: take the recommended default and record it; reversible research decisions).

- Q: Which recorded runs are counted for tool calls per cell? → A: Committed and out-repo records that carry a per-cell
  tool-call count for a tools-offering arm (RC1 claude-tools and local-llm-tools bench cells, the R-1 supplement
  cells, MG-375/MG-286 summaries in baseline.md). Counts are descriptive, per run, never pooled across runs, and
  labelled "unregistered descriptive".
- Q: How are rows that duplicate another row handled? → A: Each row still gets its own outcome line; the evidence may
  point to the sibling row's evidence, and the note says "same as row N".
- Q: When does a row become `proposed` rather than `closed`? → A: Only when a product change is needed and is not
  already ledgered as an MG id; if an MG id already covers it (for example MG-1101 for the final tools-withheld
  request), the row is closed with that id as evidence.
- Q: When does a row become `owner`? → A: When settling it needs a paid run, a cap, or an owner choice between study
  designs (for example adopting a study protocol draft or unblocking RQ05).
- Q: Where does the wrong-fact study design go? → A: In this feature folder as `study-design.md`, research text only,
  no run and no spend.
- Q: What makes a row `reopened` rather than `closed`? → A: A recorded result that contradicts a current (not archived)
  text or claim the row is about, for example a current doc or code comment that states a tool benefit the records do
  not support. An archived or superseded text that is wrong is closed with a note, not reopened.
- Q: How is a row judged whose source is a table the brief forbids opening (codex-wave tables)? → A: From its summary
  and the permitted file its source_path or summary names; the note says "forbidden source not opened".

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every findings row has one outcome (Priority: P1)

**Why this priority**: the ledger acceptance requires every row to end in one outcome with evidence.

**Independent Test**: `docs/lab/paper/findings/RP-242-outcomes.tsv` has 40 data lines, the same row_keys as the findings table in the same order, and
a non-empty outcome and evidence on each line.

**Acceptance Scenarios**:

1. **Given** the findings table, **When** the outcomes file is read, **Then** every row_key appears exactly once and no other
   row_key appears.
2. **Given** a `proposed` line, **Then** its evidence names a file:line, the change and an acceptance test.
3. **Given** an `owner` line, **Then** its note states one exact question.

### User Story 2 - Tool-call counts per cell from recorded runs (Priority: P1)

**Why this priority**: the core question "how often are tools actually called" is answered only by counts.

**Independent Test**: `research.md` gives, per recorded run with a tools arm, the number of cells, cells with at least
one tool call, and the source path of each count.

**Acceptance Scenarios**:

1. **Given** a recorded tools-arm run, **Then** the share of cells with at least one tool call is stated with its source.
2. **Given** a run with no per-cell count recorded, **Then** it is listed as "count not recorded" with no estimate.

### User Story 3 - Wrong-fact tool study design (Priority: P2)

**Independent Test**: `study-design.md` names arms, the planted wrong facts, the primary outcome, the analysis by
offered arm, and the stop and spend rule (no spend without an owner cap).

### User Story 4 - Reusable rules on main (Priority: P2)

**Why this priority**: owner 2026-12-12: main gets a short instruction set, not raw tables.

**Independent Test**: the rules file meets FR-011 (rule count 5-25, Why and From on each, size under 8 KB).

### Edge Cases

- A source that the brief forbids opening (codex-wave tables, steer.md): the row is judged on its summary and on the
  permitted files it cites; the note says so.
- A source path that no longer exists at that line: evidence cites the nearest current location or the blob, and the
  note says so.
- A row that depends on the holdout: never opened; the row is judged without it.
- A count that would need a product binary to compute: not computed; recorded as "not computed (no binaries)".

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** [all]: `docs/lab/paper/findings/RP-242-outcomes.tsv` (off main, like the findings table) MUST have the header `row_key	outcome	evidence	note` and one line per findings row,
  same row_key, same order.
- **FR-002** [all]: Each outcome MUST be one of `closed`, `proposed`, `reopened`, `owner`.
- **FR-003** [all]: Each `closed` or `reopened` line MUST cite a file:line or recorded result as evidence; `reopened` is used
  only when the contradicted text is current (not archived or superseded).
- **FR-004** [all]: Each `proposed` line MUST name a file:line, the change and an acceptance test, and MUST NOT duplicate an
  existing MG id.
- **FR-005** [all]: Each `owner` line MUST state the exact question; research never resolves it.
- **FR-006** [RP-340]: `research.md` MUST report tool-call counts per cell for each recorded tools-arm run that records them,
  per run, never pooled, labelled unregistered descriptive.
- **FR-007** [RP-341]: `study-design.md` MUST describe a wrong-fact tool study (arms, planted facts, outcome, analysis by
  offered arm, spend rule).
- **FR-008** [all]: `status.md` MUST give the outcome counts, one line per proposed ask, the owner questions, the rules file
  path and its rule count, and the last commit.
- **FR-009** [all]: No build, test, product binary, paid call, network download, sub-agent or push; only this folder, the
  outcomes file and the rules file are edited.
- **FR-010** [all]: The holdout paths and the forbidden files of the brief MUST NOT be opened, listed, hashed or searched.
- **FR-011** [RP-340, RP-341, RP-342]: The rules file `docs/lab/paper/rules/RP-242-tool-grounding.md` (goes to main) MUST have a title, one line
  on what it applies to, 5-25 numbered imperative rules each with `Why:` (one line) and `From:` (at most 3 row_keys or
  RP ids, else a count), a `Checklist items` section of speckit-checklist questions, a `Prompt guidance` section only if
  rules apply to prompts or briefs, no row tables, no copied source text over 15 words, and stay under 8 KB.
- **FR-012** [RP-342]: `study-design.md` MUST also give a trace-coding plan: coarse stage and role codes, two labellers
  with agreement reported, codes checked against known causes, and replay from the causing step.
- **FR-013** [all]: the converge report MUST state each child's outcome against its acceptance line and the status
  research proposes for it.

### Key Entities

- **Outcome line**: row_key, outcome, evidence, note.
- **Count line**: run, arm, cells, cells with a tool call, total calls if recorded, source path.

## Success Criteria *(mandatory)*

- **SC-001**: 40 of 40 findings rows have exactly one outcome line with evidence.
- **SC-002**: 100% of proposed lines carry file:line, change and acceptance test; 100% of owner lines carry a question.
- **SC-003**: Every recorded tools-arm run found has a count line or a "count not recorded" line.
- **SC-004**: 0 reads of holdout or forbidden paths; 0 builds, tests or paid calls.
- **SC-005**: The rules file has 5-25 rules, each with Why and From, and is under 8 KB.

## Assumptions

- Recorded results are final and read-only; the RC1 records under `C:/GIT/MidiGenesis-out` are readable.
- The findings table is final for this record (40 rows; the ledger description's "22" is an older count).
- Times EST.
