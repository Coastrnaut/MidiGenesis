# Feature Specification: RC1 supplement R-1..R-6 descriptive report (RP-193)

**Feature Directory**: `specs/rp-193-rc1-supplement-r-1`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger entry RP-193 (`docs/lab/paper/ledger.json`), bound 2026-12-10 from `alloc-research.md`
table A (owner 18:05 EST "Draft and bind tonight"; steer.md 844e3741f). Description from
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-193 block): report the six paid supplement
blocks R-1..R-6 apart from RC1 (XC-13), descriptive only, from the frozen protocol (commits 943095e2f and fe52db931).
Predecessors: T6; RP-031.

## Context

The RC1 exploratory supplement (deviation item 36) is six ranked paid blocks run on the frozen build 3190b5597 after
paid supplement stage 2. Its frozen protocol is `docs/lab/research-review-audit/rc1-supplement-spend-plan.md` at
943095e2f (blob sha256 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205), recorded before any call in
`docs/lab/paper/v2/rp031-stage1-commands.md` at fe52db931 (line 265). Research's per-block checks are defined in
`docs/lab/research-review-audit/rc1-supplement-block-checks.md` §3: 15 common checks (K01-K15) and block-specific
checks (E1, E2, S1-S4, D1), 15 to 21 per block, 105 in all (§3.3). The planned units and allocations are in
`docs/lab/paper/experiments.md` §6.5 (EXP 749-754). Its outcome shell (EXP 764-771) is empty. The closeout checklist
row XC-13 (`x06-research-closeout-checklist.md:139`) says supplement blocks are reported apart, descriptive only.

The blocks have been recorded by the lead and checked by research, but the report is open, and its predecessors (T6,
RP-031) have not passed. This feature therefore builds the report outcome-blind now and leaves every value for the
fill after T6.

"Descriptive only" means: counts, statuses, costs and check verdicts per block; no p value, test, interval used as a
test, effect claim, ranking of arms or blocks, or pooling with RC1, with another block, with stage 1/2 or with any
later lane (EXP 726-729).

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Where does the report live? → A: One working note, `A/rp193-supplement-report.md` (`A/` =
  `docs/lab/research-review-audit/agents-1210b/`), named by feature id; it becomes the supplement section of the RP-031
  report (XC-13) at the docs merge. No new top-level file.
- Q: May the per-block check verdicts already written in the block-checks file's "Record" section be copied now? → A:
  No. That section is a run record; it is read only after T6 releases it. Now the report holds each check's definition
  and source, with the verdict cell "[T6]".
- Q: What counts as "billed" and "booked"? → A: billed = USD from the wire logs; booked = USD from `RV spend-total`
  (spent + reserved). Both are shown per block, labelled; a gap is stated "unreconciled, under review", never as zero
  (manuscript Slot G wording, MS 1002-1005).
- Q: How is "frozen protocol sha256 unchanged" shown? → A: by recomputing the sha256 of the protocol file at HEAD and
  at 943095e2f, and confirming fe52db931 records the same value; plus `git log 943095e2f..HEAD` on the file is empty.
  The same is done for the stage 2 text `paper/v2/paid-supplement-draft.md` (registered sha256 cbab5b65..., EXP 684).
- Q: What if a block was cut or not run? → A: its row states "cut to n by the fit rule" or "not run (reason)" from the
  fit log (F1-F6); its checks are reported for the units run, and K05's tally carries the not-run units.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Each block's checks reported with source (Priority: P1)

A reader opens the report and finds, for each block R-1..R-6, every check that applies (15-21), with its pass
condition source and, after the fill, its verdict and the evidence line it rests on.

**Why this priority**: The acceptance asks for each block's 15-21 checks reported with source.

**Independent Test**: 105 check rows (15 + 17 + 18 + 21 + 16 + 18), each with a source.

**Acceptance Scenarios**:

1. **Given** block R-4, **When** its section is read, **Then** it lists K01-K15, E1, E2, S1, S2, S3, S4 (21 rows), each
   citing the block-checks file line of its definition and the evidence item it needs.
2. **Given** the fill after T6, **When** a verdict is written, **Then** it cites the lead's evidence (log line or
   sha256) and the Record section line.

---

### User Story 2 - Protocol integrity proven (Priority: P1)

A reader sees that the frozen protocol is byte-identical to the frozen commit.

**Why this priority**: The acceptance asks that the frozen protocol sha256 be unchanged.

**Independent Test**: The report shows the recomputed sha256 at HEAD and at 943095e2f, the recorded value at
fe52db931, and an empty change log since 943095e2f.

**Acceptance Scenarios**:

1. **Given** HEAD, **When** the protocol file is hashed, **Then** the value equals 0802454d5c0908be43799b7a33c52a4121a757398ef99d519c87bdc109174205, recorded at
   fe52db931.

---

### User Story 3 - Spend shown billed and booked, with no pooled or inferential statement (Priority: P1)

A reader sees per block the planned allocation, billed USD and booked USD side by side, and no sentence that pools or
infers.

**Why this priority**: The acceptance asks for billed vs booked and 0 pooled or inferential statements.

**Independent Test**: A spend table with planned / billed / booked per block (filled after T6); a wording screen of
the report finds 0 pooled or inferential statements.

**Acceptance Scenarios**:

1. **Given** the spend table, **When** read, **Then** each block has planned (from protocol), billed and booked columns.
2. **Given** the report text, **When** screened, **Then** no sentence contains a test, p value, effect claim, ranking or
   pooled figure.

### Edge Cases

- A block cut by the fit rule (F3) or stopped by S1 room: its K05 tally carries "not run (cap)" / "not started (room)".
- R-2's A-high split at 6 cells (E2) with a replayed checkpoint: K04 expects replayed 6 on the second line.
- R-5's offline rank (D1) at 0 USD: billed 0 for the rank step; spend-total unchanged across it.
- A check that cannot be verified from the evidence given: verdict "not verifiable (missing <item>)", never pass.
- Check K14 was replaced on 2026-12-10 (block-checks line 91 points to a replacement row in the Record section, read only after T6): both the original
  and the replacement are named.
- Label collision: "R-1..R-6" are blocks, not closeout receipts ("Receipt 1..4") or register rows (R-01..R-29).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST list, per block, every applicable check from block-checks §3.3 with id, name, the line of
  its definition, and the evidence item (block-checks §4) it needs.
- **FR-002**: Verdicts MUST be left "[T6]" until T6 and RP-031 allow the Record section and evidence to be read; then
  each verdict cites its evidence.
- **FR-003**: The report MUST show the protocol sha256 at HEAD and at 943095e2f, the value recorded at fe52db931, and
  that no commit changed the file after 943095e2f; and the same for the stage 2 text against EXP 684.
- **FR-004**: The report MUST hold a per-block spend table: planned allocation (protocol §3 / F4), billed (wire logs),
  booked (spend-total), with gaps labelled "unreconciled, under review".
- **FR-005**: The report MUST state the descriptive-only rule and list forbidden statement types (test, p value,
  interval used as a test, effect, ranking, pooling with RC1, stage 1/2, another block or a later lane).
- **FR-006**: The report MUST be screened for pooled or inferential statements, with the count (target 0) and the
  method in plain words.
- **FR-007**: The fit log facts (F1-F6: S0, R0, CAPS, included ranks, allocations, protocol hash, lines checked) MUST
  have rows, "[T6]" until filled.
- **FR-008**: No run output, cells file, MidiGenesis-out folder, rulings file, holdout path or the block-checks
  "Record" section may be read before T6; no frozen or registered file edited.

### Key Entities

- **Block**: R-1..R-6 with arm, planned units, allocation, status.
- **Check**: id, block, definition line, evidence item, verdict, evidence citation.
- **Spend row**: block, planned, billed, booked, gap label.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 105 check rows (R-1 15, R-2 17, R-3 18, R-4 21, R-5 16, R-6 18), 100% with a definition source.
- **SC-002**: Protocol sha256 at HEAD = at 943095e2f = recorded at fe52db931 (0802454d...); 0 commits on the file since.
- **SC-003**: 0 pooled or inferential statements in the report.
- **SC-004**: 6 spend rows with planned, billed and booked columns (billed and booked filled after T6).
- **SC-005**: After the fill, 105 of 105 verdicts with an evidence citation (blocked until T6).

## Assumptions

- T6 and RP-031 have not passed at writing; the Record section of the block-checks file is not read.
- The protocol's planned figures and the block-checks definitions are pre-run text (written 2026-12-09 before any
  supplement call, block-checks line 3).
- The research lead commits; no branch is created.
