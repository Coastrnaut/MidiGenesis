# Feature Specification: Constrained decoding, validation feedback and repair loops (RP-241)

**Feature Directory**: `specs/rp-241-constrained-decoding-repair`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Research ledger RP-241 (P3, kind research). Findings table:
`docs/lab/paper/findings/RP-241.tsv` (43 rows: 24 research, 19 engineering or Codex). Acceptance (verbatim): "Every row
of the findings table has a rationale and a reopen_if; the named analysis is done or an owner ruling is recorded; every
row ends closed (information only, kept), proposed (new MG ask to engineering, with evidence) or reopened". Shared
brief: `docs/lab/idea-inventory/rp-analysis-brief.md`. Design: `docs/lab/idea-inventory/rp-findings-design.md`.

## Context

The research question is: does grammar- or schema-constrained decoding, validator-guided repair or external feedback
beat post-hoc validation, resampling, self-critique or random search at equal cost? The 43 findings rows are ideas,
review findings and research asks collected from the paper evidence, literature notes, review archives and engineering
or Codex readers. This record gives each row one outcome with evidence. It does not run any new model call, build or
test: the analysis is a re-read of recorded results, repair logs, literature notes and product files.

**Terms used in this spec**

- **Findings row**: one data line of the findings table, keyed by its `row_key`.
- **Outcome**: one of `closed`, `proposed`, `reopened`, `owner`, as defined in the shared brief.
- **Recorded result**: a result file already in the repository or in `C:/GIT/MidiGenesis-out` (rc1/...), read-only.
- **Evidence**: a file path with line numbers, a git blob id, or a recorded result id that settles the outcome.
- **Equal cost**: the same number of model calls (or tokens) and the same evaluation budget per arm.
- **Paid arm**: any comparison that needs a provider call that costs money; it needs an owner ruling.

## Scope after the split (2026-12-12)

The research lead (12-12 ~12:30 EST) reports that main's research ledger split RP-241 into four child items (field
parent "RP-241"); RP-241 itself is "superseded". This record now serves those children. Each FR and task names the child
it serves, and the converge report states each child's outcome against its acceptance line. The ledger is not edited
here; the proposed child statuses go to the research lead.

| Child | Title | Acceptance (from the ledger on main) |
|---|---|---|
| RP-336 | Constrained decoding vs validate-after-generation | Provider schema-subset fit checked; a constrained arm on the local model reports prevented failures and cost per accepted plan against post-hoc validation. |
| RP-337 | Repair vs resample and the kind of feedback | Matched-budget arms report regressions per cycle and accepted outcomes for located repair, resampling, verdict-only, itemised, self-critique and LLM-critic text. |
| RP-338 | Candidate selection and search honesty | X7 rerun redesigned with negatively correlated objectives and expected front size; E11 (MG-782) reported; guided vs random search tested with significance. |
| RP-339 | MGL diagnostics and failed-cell tallies | Each result is cited with its denominator and locator in the paper's MGL section. |

Rows of the RP-241 table that the split dropped as information-only (the argument-node rows and three archived review
rows) keep a line in the outcomes file with child "-" and outcome `closed`.

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: A row asks for a new run (local model or paid) that has not been done. Which outcome? → A: If it needs a paid arm
  or a cap, `owner`, with the exact question. If it needs only offline binaries or a product change, `proposed` with
  file:line, change and acceptance test. If the recorded evidence already answers it, `closed`.
- Q: Several rows repeat the same idea (duplicates across readers). → A: Each row still gets its own line; duplicates
  share the outcome and cite the lead row in the note.
- Q: Rows whose source is a Codex wave table (never opened under the hard rules). → A: Judge them from the row's own
  summary and the underlying source file the summary names (for example the archived PL review); never open the wave
  table.
- Q: How many proposed asks may one idea produce? → A: At most one ask per distinct product change; duplicate rows
  point to the same ask.
- Q: What counts as "the named analysis is done" when no offline run is made? → A: The re-read of recorded plans,
  repair logs and literature notes, written per row in the evidence and note columns, with the gap named.
- Q: A row asks for something the product or an existing MG or RP item already does or owns. Which outcome? → A:
  `closed`, citing the product file:line or the owning MG/RP entry; no duplicate ask is raised.
- Q: A row is a "research ask" from an engineering or Codex reader that only routes a measurement to research (no
  product change named). Which outcome? → A: `closed` when the measurement is owned by a recorded or pending
  experiment entry (cite it), `owner` when the measurement needs a paid arm that no approved cap covers.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every row has one outcome with evidence (Priority: P1)

A reviewer opens `docs/lab/paper/findings/RP-241-outcomes.tsv` (the outcomes file) and finds one line for each of the 43 findings rows, with the same row_key, one outcome
and evidence that can be checked.

**Why this priority**: this is the record's acceptance.

**Independent Test**: Compare the row_key column of the outcomes file with the findings table: same 43 keys, no extra, no
missing; every outcome is one of the four values; every evidence cell is non-empty.

**Acceptance Scenarios**:

1. **Given** the findings table with 43 rows, **When** the outcomes file is written, **Then** it has 43 data lines with the
   same row_keys in the same order.
2. **Given** a row marked `proposed`, **When** a reviewer reads its evidence, **Then** it names a file:line, the change
   and an acceptance test.
3. **Given** a row marked `owner`, **When** a reviewer reads its note, **Then** it gives the exact question for the owner.

### User Story 2 - Status summary for the lead and research (Priority: P2)

The lead reads `status.md` and sees the outcome counts, one line per proposed ask, the owner questions and the last
commit.

**Why this priority**: the lead routes asks to engineering and questions to the owner from this file.

**Independent Test**: The counts in status.md equal the counts in the outcomes file.

**Acceptance Scenarios**:

1. **Given** the outcomes file, **When** status.md is written, **Then** its four counts add to 43 and match the file.

### User Story 3 - Answer to the research question (Priority: P3)

A paper writer reads a short answer to the research question, based on the recorded evidence, with the gaps named.

**Why this priority**: it helps the paper's limitation wording, but the per-row outcomes come first.

**Independent Test**: status.md has an "Answer" section that cites at least one recorded result or file per arm
(constrained decoding, validator repair, self-critique, random search) or says no recorded result exists.

**Acceptance Scenarios**:

1. **Given** the recorded evidence, **When** the answer is written, **Then** no claim goes beyond what a cited file shows.

### Edge Cases

- A cited source file has moved or been archived: search by file name (holdout pruned) and cite the current path.
- A cited blob is missing: mark the row from its summary and the nearest current file, and say so in the note.
- A row's summary is cut off: read the source lines it names.
- A row would need the holdout: it is `owner` and the holdout is never opened.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** (RP-336..339): The outcomes file `docs/lab/paper/findings/RP-241-outcomes.tsv` MUST have the header `row_key	outcome	evidence	note` and one line per findings row, in table
  order, with the same row_key.
- **FR-012** (RP-336..339): Each outcome line's note MUST start with the child id it serves (`RP-336`..`RP-339`, or
  `-` for a dropped row).
- **FR-013** (RP-336..339): The converge report MUST state, per child, whether its acceptance line is met, partly met
  or open, and the status research proposes for it.
- **FR-002**: Each outcome MUST be one of `closed`, `proposed`, `reopened`, `owner`.
- **FR-003**: Each `closed` row MUST cite the file:line, blob or recorded result that settles it.
- **FR-004**: Each `proposed` row MUST name a file:line, the change and an acceptance test.
- **FR-005**: Each `reopened` row MUST cite the recorded result that contradicts the current text or claim.
- **FR-006**: Each `owner` row MUST give the exact owner question in the note; research never resolves it.
- **FR-007**: status.md MUST give the four outcome counts, one line per proposed ask, the owner questions, the rules
  file path and its rule count, and the last commit sha.
- **FR-008**: The work MUST NOT open the holdout paths, steer.md, codex-wave or codex-exchange tables, docs/lab/owner or
  `.specify/feature.json`, and MUST NOT build, test, run product binaries or make paid or network calls.
- **FR-009**: Only files under `specs/rp-241-constrained-decoding-repair/`, the outcomes file and the rules file are
  edited (brief v2, owner 2026-12-12).
- **FR-011**: The rows MUST be distilled into the rules file `docs/lab/paper/rules/RP-241-constrained-decoding-repair.md`: a title, one line on what the rules
  apply to, 5-25 numbered imperative rules each with `Why:` (one line) and `From:` (at most 3 row_keys or RP ids, or a
  count), a `Checklist items` section and, if any rule applies to prompts, a `Prompt guidance` section; no row tables,
  no quote over 15 words, under 8 KB.
- **FR-010**: Work is committed after every skill and after every 25 rows or fewer, with no attribution lines.

### Key Entities

- **Findings row**: row_key, reader, source path, lines, summary, subtype, rationale, reopen_if.
- **Outcome line**: row_key, outcome, evidence, note.
- **Proposed ask**: target file:line, change, acceptance test, rows it covers.
- **Rule**: one imperative line, Why, From (source rows).
- **Owner question**: the question, the rows it covers, the cost or decision it needs.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 43 of 43 findings rows have exactly one outcome line (0 missing, 0 extra).
- **SC-002**: 100% of outcome lines have a non-empty evidence cell.
- **SC-003**: 100% of proposed rows name a file:line, a change and an acceptance test.
- **SC-004**: 100% of owner rows carry an explicit question.
- **SC-005**: status.md counts match the outcomes file exactly.
- **SC-006**: The rules file has 5-25 rules, each with Why and From, and is under 8 KB.

## Assumptions

- The findings table on this branch is the current one (43 rows).
- Recorded results in the repository and in MidiGenesis-out are final for this record; no new run is made.
- Ledger status, findings tables and crosswalk values are updated by the lead, not by this record.
