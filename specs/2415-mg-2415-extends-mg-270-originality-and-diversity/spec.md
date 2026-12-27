# Feature Specification: MG-2415 Batch diversity compared with the reference set's own diversity

**Feature Branch**: `feat/spec-ahead-10` (spec directory `2415-mg-2415-extends-mg-270-originality-and-diversity`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "MG-2415 (extends the passed MG-270): compare the batch's diversity with the reference set's @ diversity-report [test-addition]; test backlog.r8_142.ac01; planted: MG-270 behaviour reverted to its passed state, so the ask fails."

## Reading of the ledger text (smallest testable reading)

MG-270's batch diversity report measures how varied a batch is (duplicate rate, nearest-neighbour distances) and how
much of a reference set it reaches (coverage, nearest reference per item). It never measures the reference set's own
variety, so a person cannot say whether the batch is more or less varied than the references it is compared with.
The reading used here: the report gives, beside the batch's figures, the same figures for the reference set, measured
by the same rules, plus the mean distance between the two sets, and the difference batch minus reference. MG-270 at its
passed state has none of these, so the planted reversal fails the test.

## What is already on main

MG-270 (`specs/270-mg-270-originality-and-diversity`): fingerprints, pairwise similarity, duplicate rate, mean and
minimum nearest-neighbour distance, coverage and nearest reference per item. Those values and rules are unchanged.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is a documented, reversible default chosen by the agent, not an owner approval.

- Q: Where does the person see the comparison? → A: In the batch diversity report itself (the MG-270 report that the evolution lab and the metric test tool read). No new command is added: the product has no batch diversity command today, and a command would be a new capability with its own id.
- Q: Which rules give the reference set's duplicate rate? → A: The batch rules applied to the references in their given order: a later reference duplicates an earlier one at similarity at or above the same threshold (0.8 by default), and the rate is duplicates / references with a fingerprint.

### Session 2026-12-23

- Q: Where do the fixture's expected values come from? → A: They are pinned in the test from a hand computation recorded in research.md (reference mean and minimum nearest distance, batch, reference and between-set means, three differences); SC-001 says so (reader acac, 2026-12-23, comparison.md CHK008, requirements.md #7).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Is the batch more or less varied than the references? (Priority: P1)

A person compares a batch of generated songs with a reference set of the project's own fixtures. Beside the batch's
duplicate rate and mean nearest-neighbour distance, the report shows the reference set's duplicate rate and mean
nearest-neighbour distance (each reference compared with the other references), the mean distance over all pairs inside
the batch and inside the reference set, the mean distance over all batch-to-reference pairs, and each difference
batch minus reference.

**Why this priority**: the whole of AC-1 (R8-142, source unit CX008-0180).

**Independent Test**: a batch of four songs where two are near copies, compared with four references that are all
different, shows a batch duplicate rate of 0.25 against a reference duplicate rate of 0, and a lower batch mean
nearest-neighbour distance than the reference one: the duplicate-rate difference is +0.25 and the nearest-distance difference is negative.

**Acceptance Scenarios**:

1. **Given** the fixture batch and references, **Then** the reference figures, the between-set mean and the differences have the expected values to 1e-12.
2. **Given** fewer than two references with a fingerprint, **Then** the reference figures and differences are marked unknown, never zero.
3. **Given** the MG-270 behaviour reverted (no reference figures), **Then** the test fails.
4. **Given** the same batch and references, **Then** every MG-270 value (duplicate rate, nearest distances, coverage, nearest reference) is exactly the same as before.

### Edge Cases

- A reference without a fingerprint (too few notes) is left out of the reference figures, as it is left out of coverage today.
- A batch with fewer than two fingerprinted items: batch figures unknown as today; the differences are unknown.
- Pairs are counted once each (unordered) for the mean pairwise distances.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The report MUST give the reference set's duplicate rate (references in given order, the same threshold) and mean and minimum nearest-neighbour distance, computed by the MG-270 rules over the references alone.
- **FR-002**: The report MUST give the mean pairwise distance inside the batch, inside the reference set, and between the two sets.
- **FR-003**: The report MUST give the differences batch minus reference for the duplicate rate, the mean nearest-neighbour distance and the mean pairwise distance.
- **FR-004**: Each figure MUST say whether it is known; an unknown figure is never shown as a number. Reference duplicate rate and nearest distances need at least two fingerprinted references; a mean pairwise distance needs at least one pair; the between-set mean needs at least one fingerprinted item on each side; a difference is known only when both sides are.
- **FR-005**: All MG-270 values, the reference provenance rule and the disclaimer ("a similarity measurement, never a legal determination") are unchanged; offline, references passed in memory only.

### Key Entities

- **Reference comparison**: reference duplicate rate, reference mean and minimum nearest distance, batch, reference and between-set mean pairwise distance, three differences, a known flag for each.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the fixture the reference figures and differences match the expected values (backlog.r8_142.ac01). The fixture's expected values are pinned in the test from a hand computation recorded in research.md (reference mean and minimum nearest distance, batch, reference and between-set means, three differences).
- **SC-002**: With MG-270 reverted the same test fails (planted, backlog.r8_142.ac01_planted).
- **SC-003**: Every MG-270 value on the existing diversity fixtures is identical before and after.

## Assumptions

- The comparison describes the two sets; it is not a judgement and feeds no song score, no metric and no CHART input; no registry row.
- The references are the caller's own fixtures or outputs, as MG-270 requires; no corpus is read.
