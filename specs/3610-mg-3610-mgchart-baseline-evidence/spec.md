# Feature Specification: MG-3610 · F03 Baseline evidence and 200-title inventory

**Feature Branch**: `speckit/f-catalogue-a` (spec written after the work, describing it as built)

**Created**: 2026-12-17

**Status**: Draft (retrospective)

**Input**: User description: "MG-3610 (F03 Baseline evidence and 200-title inventory), as built and accepted in the
ledger." Programme row F03 of the MGChart takeover programme (owner decision 115, 2026-12-16; MGCHART-TAKEOVER.md on
steer/codex). Ledger scope: serial CLI baseline, shareable fixtures separate from private data, 200-title join of
installed baselines, installed200, assignments, latest14, goldlatest and the CLI overlay, plus the F14 fault cases
captured on disposable copies. Ledger acceptance: the 200-title table joins by ID and version with every title accounted
for, earlier receipts preserved, checkpoint 03.1 recorded as unknown, and private data kept out of git.

## Clarifications

### Session 2026-12-17

Resolved autonomously (no owner available; documented defaults under the standing autonomy rule).

- Q: Is the strict starting count the 7 reported installed V3 qualifiers or the independently rechecked count? → A: Both
  are kept: "reported installed" = 7 stays as an earlier receipt; the strict starting count is the rechecked one
  (0 creditable under 8C; under decision 128: 0 creditable, 2 creditable-pending-receipts, 5 blocked). The difference is
  disclosed as a correction to the baseline, never an overwrite.
- Q: Where do the F03 records live, given that private data stays out of git? → A: In the private working folder
  (`MidiGenesis-tmp/f03` for the join, `MidiGenesis-tmp/f03b` for the strict recheck); this spec and its tasks cite
  them by path and SHA-256 only.
- Q: Does F03 make the fault copies or only list them? → A: F03 lists them with source and expected result; F14
  (MG-3621) makes the disposable copies and replays them before and after F11. F03 changes no original file.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One fixed inventory of the 200 titles (Priority: P1)

Before any runner, scorer or catalogue change, the programme lead needs one table that says, for each of the 200 funk
titles, which version is installed, which parent it came from, whether it belongs to the 14-title study or the four-pair
CLI overlay, and what is unknown about it. Every later result (F15-F19 score checks, F24 counts, F29 reconciliation) is
compared against this table, never the other way round.

**Why this priority**: every later "how many titles advanced" claim needs a fixed denominator and a fixed starting
state. Without it, a replay or a renamed file could change the count.

**Independent Test**: run the read-only join twice on the same private inputs; the table has 200 rows, no duplicate ID,
identical ID sets across the three sources, and the second run gives the same table byte for byte.

**Acceptance Scenarios**:

1. **Given** the private inputs (installed200, installed baselines, assignments, latest14, goldlatest, verified pairs,
   title scores), **When** the join runs, **Then** it produces one row per ID (200), joined by ID and version, and the
   check record shows 0 duplicates and identical ID sets.
2. **Given** the joined table, **When** the counts are read, **Then** installed V3 = 7, study = 14 (all inside the 193
   installed V2 titles), beyond the study = 179, and 7 + 14 + 179 = 200.
3. **Given** an input whose digest differs from the digest quoted in the handoff, **When** the join runs, **Then** the
   mismatch is listed in the check record instead of being silently used.

---

### User Story 2 - Checkpoint 03.1 and other unknowns stay explicit (Priority: P1)

The lead needs the uncertain items written down as unknown rather than guessed: checkpoint 03.1, sound evidence, the
lineage edges into the study starts, and any title whose files cannot be read.

**Why this priority**: the ledger acceptance names checkpoint 03.1 recorded as unknown; a guessed state would let a
later step credit a title on evidence that does not exist.

**Independent Test**: read the per-title unknowns column and the checkpoint 03 / 03.1 section of the predeclared
record; every title carries "sound evidence unknown", and no checkpoint 03.1 project is a parent, installed version or
tier.

**Acceptance Scenarios**:

1. **Given** the checkpoint 03.1 projects, **When** the inventory classifies them, **Then** each of the 7 is recorded as
   not installed, without a trust receipt and never a parent, and the missing render folder is recorded.
2. **Given** a title whose files are missing, **When** the join runs, **Then** it is reported as unknown (missing files
   list), not dropped.

---

### User Story 3 - Earlier receipts and the strict starting count are preserved and rechecked (Priority: P2)

The lead needs the seven reported installed V3 qualifiers rechecked independently against their V2 parents with the
product scorer, without changing any installed file, so the strict starting count is a verified fact.

**Why this priority**: F24 counts additions from a starting count; a wrong starting count corrupts every later rate.

**Independent Test**: re-run the scorer on the seven V3/V2 pairs from a copied binary; every call returns verified and
the per-title verdict table is reproduced; installed file digests are unchanged afterwards.

**Acceptance Scenarios**:

1. **Given** the seven installed V3 titles, **When** each is scored against its V2 parent, **Then** each row records
   CHART, MIDI and the strict-contract checks, and the starting count states how many pass under the current contract.
2. **Given** the earlier receipts, **When** the recheck finishes, **Then** they are preserved unchanged and any
   disagreement is recorded as a correction, not an overwrite.

---

### User Story 4 - Fault cases listed before F11 changes the baseline (Priority: P2)

The lead needs the fault cases for F14 (stale parent, duplicate ID, missing metric, refusal branch, exact threshold,
linked-only gain, source mismatch, tie, interrupted run and the others) listed with their sources and expected results
before any refactor, so F14 can replay them on disposable copies before and after F11.

**Independent Test**: the predeclared record has one row per fault case with source and expected result; no original
file was modified.

**Acceptance Scenarios**:

1. **Given** the predeclared record, **When** F14 starts, **Then** each case names its source to copy and its expected
   result (for example: duplicate ID is rejected, stale parent is incomparable, missing metric is refused).

### Edge Cases

- A study start whose source differs from the installed V2 source: the edge is recorded as unproven, not assumed.
- A sheet older than the current study reference (Latest pairs vs goldlatest for 8 IDs): recorded as a field issue, the
  newer reference wins, and it is not counted as a hash mismatch.
- Timing groups whose sizes equal the study sizes (14/179): recorded as separate groups; membership is not inferred
  from size.
- A retained render whose MIDI changed after the render: the WAV-to-MIDI link is recorded as unproven.
- Re-running a title that already qualifies, or replaying the same rows twice: adds nothing to any count.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The inventory MUST hold exactly one row per title ID (200), joined by ID and installed version from the
  installed list, the installed baselines and the assignments (identity, lead, credit, location).
- **FR-002**: The join MUST verify each input file against the digest quoted in the handoff and record every mismatch
  and every missing file.
- **FR-003**: The inventory MUST mark study membership (latest14 = goldlatest = title scores), the four-pair CLI overlay,
  the seven pilot controls and the timing groups as separate columns.
- **FR-004**: The check record MUST state the counts 7 + 14 + 179 = 200, that the 14 and the 179 are inside the 193 V2
  titles, that no ID is duplicated and that the three ID sets are equal.
- **FR-005**: Checkpoint 03.1 MUST be recorded per title as unknown: not installed, no trust receipt, never a parent.
- **FR-006**: Every title MUST carry its unknowns explicitly (at least: sound evidence unknown).
- **FR-007**: The seven installed V3 titles MUST be rechecked against their V2 parents with the product scorer run from
  a copied binary, and the strict starting count MUST be stated with the failing check per title. The reported count
  (7) is kept beside it as an earlier receipt; a difference is recorded as a baseline correction.
- **FR-008**: The fault cases for F14 MUST be listed with source and expected result, to be made on disposable copies
  only; no original is changed by F03.
- **FR-009**: The expected decisions MUST be predeclared before any runner change: replaying the same rows or re-running
  an already-qualified title adds zero; an eligible outside-study title may lead; a high-scoring closed route cannot lead
  on score alone.
- **FR-010**: The 292 catalogue registration IDs MUST stay in a separate inventory (owned by F04, MG-3611), not in the
  title table.
- **FR-011**: All private data (titles, sources, MIDI, scores, receipts) MUST stay out of git; the repository cites the
  private records by path and SHA-256 only.
- **FR-012**: The work MUST be read-only on the private inputs and send nothing to any provider or network.

### Key Entities

- **Title row**: ID, installed version, lead, credit, installed source and MIDI digests, parent version and digests,
  study, overlay, control and timing-group membership, checkpoint render flags, checkpoint 03.1 status, unknowns.
- **Check record**: row count, duplicates, ID-set equality, group lists and counts, render counts, digest mismatches,
  missing files and field issues.
- **Predeclared record**: inputs with digests, the fixed cohort, the expected graph, the expected decisions, the fault
  case list, the checkpoint 03 / 03.1 ruling and the unknowns.
- **Strict recheck**: per installed V3, the scorer result against its V2 parent and each strict-contract check.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The title table has 200 rows, 0 duplicate IDs and 0 unaccounted titles.
- **SC-002**: The counts 7 + 14 + 179 = 200 hold, and the 14 study titles are all inside the 193 V2 titles.
- **SC-003**: 0 input digest mismatches and 0 missing files, or each one listed.
- **SC-004**: All 7 checkpoint 03.1 projects are recorded as unknown / not a tier / never a parent.
- **SC-005**: All 7 installed V3 titles have a recheck row; the strict starting count is stated with its reasons.
- **SC-006**: 18 fault cases are listed with source and expected result before F11.
- **SC-007**: 0 private files are tracked in git; the repository holds only paths and digests.

## Assumptions

- Depends on MG-3605 (the MGChart product baseline named by the takeover programme); its gated product is the
  reference the inventory describes. Consumers: F04 (MG-3611), F14 (MG-3621), F15-F19, F24 and F29.
- The private inputs are the ones named and hashed in the 15:29 handoff and the F01 report; F03 uses them in place.
- "Serial CLI baseline" is the per-title scorer run on the seven V3s from one copied Release binary; the catalogue's
  shareable fixtures are the committed synthetic ones under tests/catalog (F04-F09).
- The takeover's F03 text also asks for a first-crossing priority list or specific blockers. F03 gives the specific
  blockers for the 7 installed V3 titles (decision-128 verdicts); ranking the open titles for a first crossing is not in
  the ledger acceptance and belongs to Music's first action after F03 and to MG-3609 (title memory and 9A rotation).
- The F03 records are development evidence, not runs of record.
- The strict starting count uses the contract in force at the time (decision 8C, then decision 128); a later ruling
  can change a verdict and is recorded as a correction.
