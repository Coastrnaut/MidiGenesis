# Feature Specification: A reproduction that compared nothing is never "reproduced" (MG-3925)

**Feature Branch**: `feat/reproduce-and-studio-effort`

**Created**: 2026-12-22

**Status**: Draft

**Input**: Research finding (research/paper `docs/lab/research-review-audit/rp-statistics-wrap.md` section 8, the
Reproduction row and its engineering task), confirmed by the lead in code: `mg_evidence reproduce` reports "reproduced"
when nothing was compared, because the outcome depends only on whether a difference was found.

## Background

A reproduction re-runs the registered entries and compares their results with the committed ones. Since MG-3811 a full
run leaves out sealed and paid entries, and every entry that depends on them. If every entry is left out, nothing is
compared, no difference is found, and the report says "reproduced" with exit 0. A reader would take that as a
successful reproduction. This changes passed feature MG-954 (with MG-3811), so it has its own id.

## Clarifications

### Session 2026-12-22

Autonomous run: each answer is the recommended default (reversible lead decision), recorded here.

- Q: Which exit code does nothing_compared use? → A: The same non-zero validation exit as `differs`, so every caller
  that stops on a failed reproduction also stops here.
- Q: Is outcome_reason added to every report? → A: No; only to a nothing_compared report, so reports of every other
  outcome keep their bytes.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Nothing compared is reported as nothing compared (Priority: P1)

A researcher runs `mg_evidence reproduce` on a tree where every entry is skipped.

**Independent Test**: a planted root with entry E82 sealed and E83 depending on it; run `reproduce`; read the exit
code and the report.

**Acceptance Scenarios**:

1. **Given** every entry is skipped, **When** `reproduce` runs, **Then** the outcome is `nothing_compared` (not
   `reproduced`), the exit code is not 0, the report states 0 compared entries, and it says why (0 compared, the number
   skipped).
2. **Given** the same tree, **When** `reproduce --track A|B|C` runs, **Then** the exit code is still not 0.
3. **Given** one entry that is compared and whose files are equal, **When** `reproduce` runs, **Then** the outcome is
   still `reproduced` with exit 0 and 1 compared entry.

### Edge Cases

- Differences found with 0 compared entries (for example a table that differs): the outcome stays `differs`.
- A report written before this change is not rewritten or re-read differently.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When no entry was compared and no difference was found, the outcome is `nothing_compared`.
- **FR-002**: The report then also holds `outcome_reason`, naming 0 compared entries and the number of skipped entries.
- **FR-003**: The report states the number of compared entries in every case (`compared.entries`, as today).
- **FR-004**: The exit code is not 0 for `nothing_compared`, with or without `--track`. `release check` reports
  `nothing_compared` as a `reproduce_differs` defect of every release, of record or not, and the defect names the reason
  that the release manifest copied from `outcome_reason`.
- **FR-005**: One or more compared entries without differences still give `reproduced` and exit 0; differences still
  give `differs`.
- **FR-006**: No recorded reproduction report or other committed file is changed.

## Success Criteria *(mandatory)*

- **SC-001**: In the planted all-skipped case, 0 of 1 runs report `reproduced`, and the exit code is not 0.
- **SC-002**: The planted one-entry case still reports `reproduced` with exit 0 and 1 compared entry.
- **SC-003**: No committed file changes (the existing guard checks of the reproduction tests still pass).

## Assumptions

- "Compared entry" means what the report already counts in `compared.entries`: an entry with a result on at least one
  side.
- Readers of the outcome that accept only `reproduced` (release assembly, the track labels) treat `nothing_compared` as
  not reproduced. `release check` named the outcomes it reports one by one, so it needed a change: `nothing_compared` is a
  `reproduce_differs` defect of every release, of record or not, and the release manifest keeps the reason.
