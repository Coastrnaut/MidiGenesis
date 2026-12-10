# Feature Specification: RC1 stage 2 registered analysis and report (RP-031, rescoped)

**Feature Directory**: `specs/rp-031-rc1-stage2-report`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-031 "Provider experiments" (status in_progress; rescope recorded in
`progress.rescope_2026_12_10` and appended to `acceptance` on 2026-12-10, "nothing above overwritten"; bound from
alloc-research.md, owner 18:05 EST "Draft and bind tonight"; steer.md 844e3741f §8 "Statistics" and "Research order
after T6"). Description block: `docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-031).
Registered texts: `docs/lab/paper/v2/rp031-protocol.md`, `rp031-stage1-commands.md` (pre-analysis rulings),
`paid-supplement-draft.md`; report skeleton `docs/lab/paper/v2/rp031-report.md`.

## Context

RP-031's paid lines (step 0, stage 1, stage 2 at n = 30) and the supplement blocks are recorded in the ledger evidence.
What remains costs 0 USD: the offline analysis steps 1-17 of `rp031-report.md` §5, run on the frozen binaries after the
last paid line, and filling every empty table of that report (§3, §4, T1-T8, §7). Research may read run outputs only
after T6 (the outcome-release point named in steer §8 and the ledger rescope). Until then this feature prepares, outcome
blind, everything that does not need a result: a slot inventory of the report, the source and hash each slot must cite,
the method-8 pins, and the non-writer review sheet.

Method 8 stays the RC1 method: the paired intervals printed by the RC1 code are Newcombe's method 8 (plain phi), whatever
label the output carries, and the frozen code bytes are not changed (steer §8; b106 F-01). Method 10 is a separate
feature (RP-208, MG-1129) and never enters this report.

The recorded history of RP-031 (evidence, progress.done, blockers_history, rulings, deviations D32-D35) is not altered.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Where does the outcome-blind preparation live, given the report itself may be filled only after T6? → A: A
  separate research file `docs/lab/research-review-audit/rp-031/fill-record.md` (slot inventory, sources, pins, review
  sheet). `rp031-report.md` is edited only after T6, only in its empty slots and status line.
- Q: What exactly is "the method-8 bytes hash"? → A: The sha256 of the git blobs at the freeze commit 3190b5597 of the
  two files that compute the paired interval (`scripts/experiments/stats.py`, `src/analysis/experiment_stats_proportion.cpp`)
  plus the frozen `midigenesis_ws.exe` sha256 from the bin-root manifest. "Unchanged" means the same three values
  re-computed at fill time; later edits on main are not the reference and are not a failure.
- Q: Who is the non-writer reviewer? → A: A research agent or session that wrote no part of the filled report, recorded
  by name/id and time in the review sheet; it re-traces at least every number in T3, T4 and §7 and a sample of 10 other
  cells, and gives PASS or FAIL with citations.
- Q: What counts as a "released file" a number may cite? → A: A file the research lead/PM releases to research at or
  after T6 (MidiGenesis-out run files at a named out-repo commit, or offline-step outputs written after T6), cited by
  path relative to its repository root plus sha256; a file read before T6 never counts.
- Q: Does this feature mark RP-031 done? → A: No. It reports the acceptance evidence; the research lead sets the ledger
  status. RP-192 and RP-193 start their fills only after this report's non-writer PASS (their predecessor).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Outcome-blind fill preparation (Priority: P1)

**Why this priority**: it can be done now and makes the post-T6 fill mechanical and checkable.

**Independent Test**: The fill record lists every empty slot of `rp031-report.md` with section, table, row, column, the
analysis step that fills it and the source file it must cite; the count of listed slots equals a re-count of the
skeleton's empty cells.

**Acceptance Scenarios**:

1. **Given** the skeleton at its current sha256, **When** the inventory is written, **Then** every table of §3, §4,
   T1-T8 and §7 has its empty cells counted, and each table names its filling step (§5 steps 1-17) and source type.
2. **Given** the method-8 pins, **When** recomputed from git and the release manifest, **Then** the three values match
   the record.
3. **Given** the inventory, **Then** no value, outcome or run-folder content appears in it.

### User Story 2 - Post-T6 fill and trace (Priority: P1)

**Why this priority**: the acceptance of RP-031 is a filled report with every number traced.

**Independent Test**: After T6, a reader picks any number in the report and finds the released file and its sha256 in
the trace table of the fill record.

**Acceptance Scenarios**:

1. **Given** T6 has been announced, **When** the analysis steps run in §5 order, **Then** each filled slot has a trace
   row (slot id, value, released file, sha256, step).
2. **Given** a slot whose source is missing or fails its hash re-check, **Then** the slot says "unknown (reason)" and the
   trace row says why; no value is invented.
3. **Given** the filled report, **Then** 0 empty slots remain (an "unknown (reason)" or "n/a (reason)" counts as filled).

### User Story 3 - Non-writer review (Priority: P2)

**Independent Test**: A review sheet signed by a non-writer gives PASS with citations, or FAIL items that are fixed and
re-reviewed.

**Acceptance Scenarios**:

1. **Given** the filled report, **When** the reviewer re-traces T3, T4, §7 and 10 other cells, **Then** each re-trace
   matches or is listed as a finding.
2. **Given** a FAIL, **Then** the report is fixed and the reviewer re-checks only the failed items before PASS.

### Edge Cases

- A paid line ended "not_run / provenance_mismatch": its cells count 0 under ITT; slots still filled with the class.
- The Qwen stratum (T8) is not part of this release (ruling 50ee0f937): it stays "not run (ruling 50ee0f937)".
- A slot whose definition says "n/a" (arm R tool-call column without tools offered): filled with "n/a (reason)".
- The skeleton's sha changes before T6 (a ruling edit): the inventory is re-counted against the new sha.
- A reader asks for method 10: the report keeps method 8 and points to RP-208; no method-10 number is added.
- Anything from the sealed holdout: out of scope; never opened, every search prunes it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The fill record MUST be one research file, `docs/lab/research-review-audit/rp-031/fill-record.md`.
- **FR-002**: Before T6 the fill record MUST hold a slot inventory: per table of `rp031-report.md` (§3, §4, §4 totals,
  T1-T8, §7), the number of empty cells, the §5 step that fills it and the source file type it must cite, against the
  skeleton's recorded sha256.
- **FR-003**: The fill record MUST pin the method-8 bytes: sha256 of the freeze-commit blobs of `stats.py` and
  `experiment_stats_proportion.cpp` and the frozen `midigenesis_ws.exe` sha256, with the command that recomputes them.
- **FR-004**: After T6 every filled number MUST have a trace row: slot id, value, released file path (relative to its
  repository root; out-repo commit where it applies), sha256, analysis step. Only files released at or after T6 count.
- **FR-005**: A slot with no traceable source MUST read "unknown (reason)"; no value is estimated or invented.
- **FR-006**: The report MUST keep the method-8 label for paired intervals and MUST add no method-10 number.
- **FR-007**: The filled report MUST NOT pool RP-031 cells with any lane (T1b, RR, P1-P5, O) or with the supplement's
  other blocks beyond what §5 registers, and MUST keep the exploratory framing of §1.
- **FR-008**: The fill record MUST hold a non-writer review sheet (reviewer id, time EST, items re-traced, verdict,
  findings with citations).
- **FR-009**: Outcome-blind before T6: no run folder, MidiGenesis-out content, cells file, lane-log result field or
  rulings-2026-12-10.md is read; holdout paths are pruned in every search and never opened.
- **FR-010**: The feature MUST NOT alter RP-031's recorded history in the ledger, the registered texts
  (`rp031-protocol.md`, `paid-supplement-draft.md`, `rp031-stage1-commands.md`), frozen files or registration paths;
  ledger status changes are the research lead's; this feature reports the acceptance evidence only.
- **FR-012**: If a method-8 pin does not recompute to its recorded value, or the custody re-check (§5 step 2) finds a
  mismatch, the fill MUST stop at that point and the mismatch MUST be reported to the lead in the fill record; no slot
  that depends on it is filled until it is resolved.
- **FR-013**: After the fill, the report's status line MUST change from "SKELETON, no results" to "filled" with the date
  (EST) and the fill record's path; the registered sections (§1, §2, §5, §8-§10) keep their text.
- **FR-011**: The feature MUST spend 0 USD and make no provider call; analysis runs only on the frozen offline binaries
  after the last paid line (§5).

### Key Entities

- **Slot**: table, row, column, step, source type, value (post-T6), status (empty / filled / unknown / n/a).
- **Trace row**: slot id, value, file, sha256, step.
- **Method-8 pin**: path or binary, reference (commit or manifest), sha256.
- **Review sheet**: reviewer, time, items, verdict, findings.

## Success Criteria *(mandatory)*

- **SC-001**: The inventory's slot count equals an independent recount of the skeleton (difference 0).
- **SC-002**: After the fill, 0 empty slots remain in `rp031-report.md`.
- **SC-003**: 100% of filled numbers have a trace row with a file and sha256.
- **SC-004**: The three method-8 pins recompute to the recorded values at fill time.
- **SC-005**: A non-writer review gives PASS with citations.
- **SC-006**: 0 USD spent; 0 pooled statements; 0 outcome reads before T6.
- **SC-007**: The registered sections of the report (§1, §2, §5, §8-§10) are byte-identical before and after the fill
  except the status line (diff shows only table cells and the status line).

## Assumptions

- T6 is announced by the research lead/PM; this agent does not decide it.
- The released files live in the private MidiGenesis-out repository; the report cites paths and sha256 only.
- Times are EST.
- The skeleton is the 2026-12-09 version at its HEAD blob on research/paper.
