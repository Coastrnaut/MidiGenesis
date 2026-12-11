# Feature Specification: T1 and T2 reports from released files (RP-210)

**Feature Directory**: `specs/rp-210-t1-t2-reports`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-210 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §8 "Research order after T6 ($0)", item 1 "T1/T2 reports"). Acceptance: "Every figure traced to a
released file hash; labels per lane; RT PASS". Predecessor: T6. Preparation: b4
(`agents-1210b/b4-analysis-prep-t1b-t2-rr-o.md`, Part 0 G1-G5 and T2-1..T2-7, Part 2). Frozen protocol:
`docs/lab/research-review-audit/midi-lane-studies-protocol.md` (§1-§3, amendments A1-A8; sha256 9c4900dd…cb24f, cited
by deviation item 43). Allocation rule: "list/seeds/protocol committed (sha) before the run".

## Context

T1 (bench tool budget, frozen binary 3190b5597, engineering share) and T2 (role answer length and turns, unfrozen
reserve build 8555d5e46) are MIDI-lane exploratory studies, "not evidence", never pooled with RC1. Their analysis runs
only after the study's last line ends (protocol §1) and, under steer §8, only after T6 releases the run files to
research. This feature writes the two reports. Now, before any outcome is read, it fixes the analysis plan (the frozen
protocol plus b4's pre-outcome rule proposals, each with its ruling reference), the file-trace rule, the per-lane
labels and report shells with empty result slots. After T6 it fills the shells from released files only and gets a
non-writer red-team (RT) review. It does not cover T1b, RR, O, P3, P5 or P2 (RP-207).

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: What is a "released file"? → A: A run file that the T6 release record names with its path and sha256 (for
  example the T1 bench result, cells and wire log, the T2 per-song result.json files, the per-song logs and the kept
  songs' index.csv). A file not in the release record is not used; if a needed file is missing, the figure's slot says
  "not released" and a handoff item asks the lead for it.
- Q: Which analysis rules apply where the protocol is silent? → A: The frozen protocol and amendments A1-A8 first;
  then the research rulings that settled b4's G1-G5 and T2-1..T2-7, cited by section; where no ruling exists, b4's
  recommended default, marked "b4 default, no ruling". The research lead confirms the ruling references before T6;
  this agent does not read the rulings file.
- Q: Which interval does T1 report? → A: Newcombe 1998 method 10 (corrected phi numerator, b11/RP-208 definitions,
  z = 1.644854) as the primary label, with method 8 (plain phi) as a named sensitivity row, as the protocol names
  method 10 and b26/§36 correct the first T1 report. Research's own code (RP-208 function) computes both.
- Q: Does the earlier working note `t1-report.md` count as the T1 report? → A: No. It stays as a dated working note;
  the RP-210 T1 report is written fresh from released files and lists every difference from the note.
- Q: Who is the RT reviewer? → A: A research agent that wrote neither report nor the analysis plan, reviewing against
  a fixed RT list (trace, labels, rules, exclusions, interval method, no pooling, no quality claim); PASS needs every
  item met with citations.
- Q: Which code computes the T1 intervals and the T2 bootstrap? → A: Research code written into the plan file before
  T6 (standard library only, no repository import, `python -I`), with its sha256: the RP-208 Newcombe function for T1,
  and for T2 a block bootstrap using Python `random.Random(20261209)`, `choices(blocks, k=n)` per resample, the three
  estimands on the same resamples in the order tokens, loop_limit, approvals, and nearest-rank 5th and 95th
  percentiles (b4 T2-6). The code is checked on synthetic inputs only before T6.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Analysis plan fixed before any outcome (Priority: P1)

**Why this priority**: the reports are only credible if every rule is fixed before any result file is opened.

**Independent Test**: The plan file lists, per study, the unit, pairing, outcome, estimands, interval or bootstrap
method, decision rules, exclusions and the classification of every operational event, each with its source (protocol
section, amendment, ruling reference or "b4 default, no ruling"), and its sha256 is recorded before T6.

**Acceptance Scenarios**:

1. **Given** the protocol and b4, **When** the plan is written, **Then** every T1 and T2 rule has one source cited and
   no rule depends on a result value.
2. **Given** a rule with no ruling, **Then** it is marked "b4 default, no ruling" and listed for the research lead.
3. **Given** the plan is committed, **Then** its commit and sha256 are written in the report header before any
   released file is opened.

### User Story 2 - Report shells with traced slots (Priority: P1)

**Why this priority**: every figure must point to a released file hash (acceptance).

**Independent Test**: Each report shell has its lane label, a release-file table (path, sha256, role), and every
result slot names the released file and field it will be filled from.

**Acceptance Scenarios**:

1. **Given** the shells, **Then** each figure slot has a "source: <file>, <field>" note and an empty value.
2. **Given** the T1 shell, **Then** its label reads "MIDI lane exploratory study T1, engineering share; not evidence";
   the T2 shell reads "unfrozen build 8555d5e46, MIDI lane exploratory study T2; not evidence".
3. **Given** either shell, **Then** it contains no pooled figure with RC1, another lane or the other study.

### User Story 3 - Reports filled from released files and RT PASS (Priority: P2)

**Why this priority**: this is the acceptance, and it can only happen after T6.

**Independent Test**: Every filled figure has a released file sha256 that matches the release record; the RT review
lists each RT item with PASS and a citation.

**Acceptance Scenarios**:

1. **Given** the T6 release record, **When** a figure is filled, **Then** its source file's sha256 matches the record.
2. **Given** a figure whose file is not released, **Then** the slot says "not released" and is not estimated.
3. **Given** the RT review, **Then** the report is final only when every RT item is PASS; a FAIL is fixed and re-reviewed.

### Edge Cases

- T1 ran as two seed halves (A2); if only the seed-2 half completed, the analysis uses its complete pairs and rule (a)
  is at most 1 of 30 tools cells (A2).
- Billing refusals rerun as attempt 2: the cell is its last attempt that reached the model; earlier 0-token refusals
  are operational, counted and listed (b4 G2).
- Cap stops, budget refusals, time stops (T1 22:00, T2 22:30 Sat 2026-12-12) and the reserve 100 USD limit: rows
  missing, pairs or blocks incomplete, listed (protocol §2-§3, A6, b4 G4).
- T2 songs with 0 role loops: f undefined; the block leaves the tokens estimand only (b4 T2-1).
- T2 incomplete blocks (at most one at the cut, A6): listed, excluded from the paired analysis.
- T2 field names at 8555d5e46 are not on research/paper: the lead's field map (file:line) is accepted in a dated line
  before any result.json is opened (b4 T2-4).
- A released file changes after release (sha mismatch): the figure is not filled; handoff item.
- USD: billed USD from the wire log; a 0-token refusal is billed 0 with its booked worst case shown beside it (b4 G5).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One analysis plan file MUST be written before T6:
  `docs/lab/research-review-audit/lanes/t1-t2-analysis-plan.md`, with per-study rules and their sources.
- **FR-002**: Every rule in the plan MUST cite one source: protocol section or amendment (A1-A8), a research ruling
  reference (filled by the research lead), or "b4 default, no ruling".
- **FR-003**: One report file MUST hold both report shells: `docs/lab/research-review-audit/lanes/t1-t2-reports.md`,
  with a header naming the plan's commit and sha256, the protocol sha256 and the release record.
- **FR-004**: Each report MUST carry its lane label verbatim (US2 AS2) on its title line and on every table caption.
- **FR-005**: Each report MUST have a release-file table (path, sha256, role, release record line) and every figure
  MUST name its source file and field; a figure without a released source is "not released".
- **FR-006**: The T1 report MUST give the paired difference with the 90% method-10 interval (z = 1.644854) and the
  method-8 sensitivity row, rules (a)-(c) with their verdict sentence (protocol §2), exclusions and the sensitivity
  analysis counting refused cells as not accepted, and a list of every difference from the working note
  `t1-report.md` (read only after T6).
- **FR-007**: The T2 report MUST give the three estimands with 90% percentile bootstrap intervals over complete blocks
  (10,000 resamples, seed 20261209, generator as fixed in the plan), the tokens and turns decision rules, the A4
  `budget.tokens` and reduced-cap counts per cell, and the secondaries (protocol §3).
- **FR-008**: Each report MUST report n, cost (billed and booked), every failure and every exclusion, and contain no
  pooled figure and no quality or listening claim.
- **FR-009**: An RT review MUST be recorded in `docs/lab/research-review-audit/lanes/t1-t2-reports.md` §RT by a
  non-writer, item by item against the RT list fixed in the plan file (RT-1..RT-10), with PASS/FAIL and citation.
- **FR-010**: Outcome-blind now: no run folder, cells file, result.json, lane-log result field, the existing T1 result
  values, rulings-2026-12-10.md or holdout path (every find or grep prunes it); no build, binary, token, ctest, send or
  driver run. After T6, only released files are read.
- **FR-011**: Lead-owned facts (release record, field map, attempt-2 suffix) are asked in
  `specs/rp-210-t1-t2-reports/handoff.md`.
- **FR-012**: The plan MUST contain the analysis code (T1 intervals, T2 bootstrap) with its sha256, checked before T6
  on synthetic inputs only (a planted T2 table with a known effect and the RP-208 golden rows).

### Key Entities

- **Plan rule**: study, topic, rule text, source, status (protocol / ruling / b4 default).
- **Released file**: path, sha256, role, release record line.
- **Figure slot**: study, name, source file, field, value, verdict.
- **RT item**: id, question, verdict, citation.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of plan rules cite a source; the plan's sha256 is recorded before T6.
- **SC-002**: 100% of filled figures trace to a released file whose sha256 matches the release record.
- **SC-003**: 2/2 reports carry their lane label on every caption; 0 pooled figures.
- **SC-004**: RT review PASS on 100% of RT items.

## Assumptions

- T6 releases the T1 and T2 run files with a release record (paths and sha256).
- The research lead supplies ruling references for G1-G5 and T2-1..T2-7 (this agent does not read the rulings file).
- RP-208's function is the research code for Newcombe intervals.
- Times are EST. The research lead commits.
