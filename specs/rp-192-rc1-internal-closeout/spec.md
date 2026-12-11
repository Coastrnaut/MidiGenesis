# Feature Specification: RC1 internal closeout record (CR-28) (RP-192)

**Feature Directory**: `specs/rp-192-rc1-internal-closeout`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger entry RP-192 (`docs/lab/paper/ledger.json`), bound 2026-12-10 from `alloc-research.md`
table A (owner 18:05 EST "Draft and bind tonight"; steer.md 844e3741f). Description from
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-192 block): the RC1 internal closeout record,
separate from any study, registration or publication: receipts 1-4, M-28/M-29, the 20 placeholders, REV-17/A-D, the
per-entry disclosure register (REV-11), and E44-r2 as class D final in its own row with no rerun. Folds RP-A (R19-01,
02, 09, 17, 36). Predecessors: T6; RP-031.

## Context

`A/` = `docs/lab/research-review-audit/agents-1210b/`. The closeout pieces exist in separate records:

| Piece | Current record |
|---|---|
| Receipts 1-4 (record, review, provenance/reproduction/limitations, first draft + transition) | `A/b102/part-2-coverage-receipts-funds.md` §4.1; receipt 1 stage 1 `A/b96-receipt1-process-inventory.md` (623483ccc), refresh `A/b109-receipt1-refresh.md` (8f4e81db2) |
| M-28, M-29 (open minors of the receipt 2 review b97) | `A/b100-minors-log.md:83-85`; close conditions `A/b102/part-2-coverage-receipts-funds.md` §4.4 |
| The 20 placeholders (b97 count at 076ed1d28) | b97 / b102 §4.1; current marker list `A/rp188-recheck.md` §C (29 markers at 28f76ee28) |
| REV-17 and the A-D dispositions | `A/b102/...` §4.4; `A/b76/r19-36-rev-closeout.md`; A-D definitions and provisional classes `A/b70/part-2-reuse.md` |
| Per-entry disclosure register (REV-11) | `docs/lab/research-review-audit/rc1-disclosure-register.md` §2 (42 entries, one disclosure sentence each); `rev11-limitations-register.md`; `rev11-fill-sheets.md` |
| Run inventory (XC-09) and closeout checklist | `docs/lab/research-review-audit/x06-research-closeout-checklist.md`; `docs/lab/paper/experiments.md` §5.3, §6.3, §6.5 (empty outcome shells) |
| Templates for the paid lanes | `A/b134-closeout-templates.md` (f9c846471) |
| E44 and E44-r2 status | manuscript Slot D (MS 948-955) and limitation 27 (MS 1519-1522): E44 not run of record, class D final; E44-r2-analysis own row, class D final, no second rerun |
| RP-A folds | R19-01, 02, 09, 17, 36 (`A/b29-13r3-research-response.md:68`; `A/b76/README.md`) |

The closeout record does not exist yet as one file. Its values come only after T6 (research's final review step) and
RP-031's end. This feature therefore has two parts: an outcome-blind part done now (the record's structure, every row
named, every value that is fixed before T6 entered with its source, every other value marked "unknown (T6)"), and a
fill part blocked on T6 and RP-031.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Where does the closeout record live? → A: One working note, `A/rp192-rc1-closeout-record.md`, merged later into
  its documentation target by the docs plan (RP-189); no new top-level docs/lab file.
- Q: Which rows does "one row per registered entry, supplement and lane" mean? → A: the 42 registered entries
  (`experiments.md` §5); the analysis-only and stopped lines beside them (E44-r2-analysis, E32-r3-analysis, E39-r2);
  RP-031 stage 1 and paid supplement stage 2; blocks R-1..R-6; and the post-RC1 lines named in manuscript Section 6.4
  (T1, T1b, T2, RR, O, O-min, plan16k, P1-a, P1-b, P2, P3, P5) plus the MIDI lane batches (deviation item 37). Lines
  that never started get a row with status "not started" or "unknown (T6)".
- Q: What may be written before T6? → A: only values fixed before T6 by registration, protocol or ruling as already
  stated in the manuscript or experiments.md (registered n, build id, statuses fixed by ruling: E43 and E63 not run
  holdout sealed; E26 not run; E44 not run of record class D final; E32 part 2 declared not run). Every count of
  attempted or evaluable units is "unknown (T6)" until filled from verified files. Nothing is read from run outputs.
- Q: Who is the "non-writer reviewer"? → A: a research agent or person who wrote none of the filled record; the
  reviewer PASS is blocked until the fill exists.
- Q: Is E44-r2 rerun? → A: No. It has its own row, class D final, "no rerun" stated in the row.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One closeout record with every row named (Priority: P1)

The research lead opens one record and finds a row for every registered entry, analysis-only or stopped line,
supplement block, paid line and lane, with status, build id and intended/attempted/evaluable counts or "unknown".

**Why this priority**: The acceptance asks for one row per entry, supplement and lane with no invented values.

**Independent Test**: Count rows (42 entries + 3 side lines + 2 paid lines + 6 blocks + 13 lanes); every count cell
holds a sourced value or "unknown (T6)".

**Acceptance Scenarios**:

1. **Given** the 42 registered entries, **When** the record is read, **Then** each has a row with registered build
   3190b5597, intended units from `experiments.md` §5.2, and attempted/evaluable "unknown (T6)" unless fixed by ruling.
2. **Given** E44-r2-analysis, **When** its row is read, **Then** it shows class D final, its own row, "no rerun".
3. **Given** a post-RC1 lane, **When** its row is read, **Then** its build is the one the manuscript names, and it is
   marked "not RC1, never pooled".

---

### User Story 2 - Receipts, minors, placeholders and REV-17 tracked to closure (Priority: P1)

The lead sees each receipt (1-4), M-28, M-29, each placeholder, REV-17 and the A-D classing with its state and what
closes it.

**Why this priority**: These are the closeout items the description names.

**Independent Test**: 4 receipt rows, 2 minor rows, one row per current placeholder marker, one REV-17 row, an A-D
column on every inventory row.

**Acceptance Scenarios**:

1. **Given** receipt 2, **When** read, **Then** it lists the open M-28 and M-29 and the placeholder count, with close
   conditions.
2. **Given** the placeholder list, **When** compared with the b97 count (20) and the current marker list (29), **Then**
   the difference is explained, not hidden.

---

### User Story 3 - Every disclosure sentence is checked present after the fill (Priority: P2)

After T6, a reviewer checks that each of the 42 per-entry disclosure sentences (REV-11) and each Table 11 disclosure
appears in the filled text.

**Why this priority**: The acceptance requires every listed disclosure sentence present; it can only be checked once
the slots are filled.

**Independent Test**: A checklist with one line per disclosure sentence and a present/absent column with a file:line.

**Acceptance Scenarios**:

1. **Given** the filled manuscript, **When** the reviewer works the checklist, **Then** each of the 42 sentences is
   found (file:line) or listed as absent with a fix.

### Edge Cases

- An entry has no run of record (E26, E43, E63, E44): status from the ruling, counts "not applicable" or "0 attempted"
  only if the ruling states it; otherwise "unknown (T6)".
- A lane had not started at writing (P2, P5 as of 2026-12-10 evening): status "unknown (T6)", never "not run".
- The b97 placeholder count (20) differs from the current marker count (29): both stated, with the commits.
- A value appears in a research working note but not in a verified result file: not copied; "unknown (T6)".
- A disclosure sentence was reworded in the manuscript after the register was written: the check accepts the same
  content and records the wording difference.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The record MUST hold one inventory row per unit listed in Clarifications Q2, with columns: status, build
  id, intended units, attempted, evaluable, A-D class, source.
- **FR-002**: Values written before T6 MUST be limited to those fixed by registration, protocol or ruling and stated in
  `experiments.md` or the manuscript, each with its source; all others MUST read "unknown (T6)".
- **FR-003**: The E44-r2-analysis row MUST read class D final, own row, no rerun; the frozen E44 row MUST read not run
  of record, class D final.
- **FR-004**: The record MUST list receipts 1-4 with current state and close condition, sourced.
- **FR-005**: The record MUST list M-28 and M-29 with close condition, and the placeholder register (b97 count 20 at
  076ed1d28 and the current markers), each placeholder with its fill source.
- **FR-006**: The record MUST state REV-17's status and close condition, and the A-D definitions' source.
- **FR-007**: The record MUST include a disclosure-presence checklist: one line per entry (42) for the REV-11 sentence
  and one line per Table 11 item, with a present/absent column blank until the fill.
- **FR-008**: The fill (attempted/evaluable counts, final classes, presence checks) and the non-writer reviewer PASS
  MUST wait for T6 and RP-031; tasks for them stay unticked and listed as blocked.
- **FR-009**: No run output, cells file, MidiGenesis-out folder, rulings file or holdout path may be read; no frozen or
  registered file edited; engineering needs go to a handoff note in the spec folder.
- **FR-010**: The record MUST say it is separate from any study, registration or publication.
- **FR-011**: The record MUST map each RP-A fold to its section (`A/b29-13r3-research-response.md:79-114`): R19-01
  (one row per entry, supplement and lane) -> inventory; R19-02 (every A-J slot with source, rule, denominator, result
  or "unknown") -> placeholder register; R19-09 (per entry, four dimensions pass/partial/fail/unknown and counts per
  A-D) -> A-D column plus a blocked fill table; R19-17 (limitations with source and impact) -> disclosure checklist
  (`rev11-limitations-register.md`); R19-36 (REV-01..18 dispositions) -> REV section, pointing to
  `A/b76/r19-36-rev-closeout.md`.

### Key Entities

- **Inventory row**: unit id, kind (entry, side line, paid line, block, lane), status, build, intended, attempted,
  evaluable, A-D class, source.
- **Receipt**: number, state, close condition, source.
- **Placeholder**: file:line, marker text, fill source, state.
- **Disclosure check**: entry or Table 11 item, sentence source, present (file:line) or absent.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 66 inventory rows (42 + 3 + 2 + 6 + 13), each with all seven columns filled by a sourced value or
  "unknown (T6)".
- **SC-002**: 0 invented values: every non-"unknown" value cites a source line.
- **SC-003**: 4 receipt rows, 2 minor rows, 1 REV-17 row, placeholder rows equal to the current marker count.
- **SC-004**: 42 REV-11 disclosure lines plus 32 Table 11 lines (items 22, 23, 25-54) in the presence checklist; after the fill, 100%
  present or each absent one fixed (blocked until T6).
- **SC-005**: After the fill, a non-writer reviewer PASS with file:line citations (blocked until T6).

## Assumptions

- T6 and RP-031's end have not happened at 2026-12-10 evening; the record is built outcome-blind now.
- `experiments.md` §5.2 registered units and the manuscript's ruled statuses are pre-run facts (experiments.md §5.1:
  "a fact fixed before the run, not an outcome").
- The research lead commits; no branch is created.
