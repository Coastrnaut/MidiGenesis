# Feature Specification: Method 10 independent check against Newcombe Table III (RP-208)

**Feature Directory**: `specs/rp-208-method-10-independent-check`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-208 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §8 "Statistics": "method-8 bytes and results stay frozen, and RC1 text says method 8. Method 10 is
independent and checked against Newcombe Table III (MG-1129, after T6)"). Acceptance: "All Table III rows reproduced
within stated rounding by research code independent of MG-1129; RC1 text still says method 8". Predecessor: engineering
MG-1129 (after T6). Sources: `docs/lab/research-review-audit/agents-1210b/b11-newcombe-method10-check.md` (Table III
transcription and the method definitions), `b18-method10-callers.md` (callers), `b26-method10-text-fixes.md` (text
fixes), `b98/stats_r8.py` (a committed research implementation, 748f80a4b).

## Context

Newcombe (1998, Statistics in Medicine 17:2635-2650) defines ten interval methods for a paired difference of
proportions. Method 8 uses the plain phi correlation; method 10 replaces the phi numerator by max(eh - fg - n/2, 0) when
eh > fg (p. 2639). The RC1 code computes method 8 while labelling it method 10 (b11, b18). Steer keeps the method-8 bytes
and results frozen and the RC1 text saying "method 8"; engineering's MG-1129 adds a real method-10 function after T6.
This feature is research's independent check of that function: research's own reference values for every Table III row,
fixed before MG-1129's output is seen, then a row-by-row comparison with MG-1129's committed goldens and test log, and a
receipt that the RC1 text still says method 8. It does not edit product code, tests, frozen files or the RC1 text.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: The Newcombe PDF is not cached in `docs/lab/pdf`, and the brief forbids downloading it. What are the printed
  values? → A: b11's transcription of Table III (pp. 2641-2642, from a copy with sha256 90a3a049…0f87, read on
  2026-12-10), cited with page numbers and marked "transcribed in b11, PDF not cached". A re-check against a cached copy
  is a separate task, blocked until the research lead caches the PDF (no download by this feature).
- Q: What is "within stated rounding"? → A: |computed - printed| <= 0.00005 for each printed limit (half a unit in the
  fourth printed decimal; printed 1.0 and 0.0 are read as 1.0000 and 0.0000). Row (1, 97, 1, 1) method 10 lower limit
  is the known print slip (b11: there eh < fg, so method 10 equals method 8 by definition; printed 0.8736 vs 0.8737);
  it is reported, not used as a golden, and does not fail the check.
- Q: What is the "research code independent of MG-1129"? → A: Two research implementations written from the paper's
  p. 2639 text only: `newcombe()` in `agents-1210b/b98/stats_r8.py` (committed 748f80a4b) and the short function written
  out in this feature's record. Both are committed before MG-1129's code or goldens are read; neither imports repository
  code.
- Q: How is MG-1129's output obtained without running binaries? → A: From engineering's committed golden file and its
  passing CTest log for MG-1129, named by commit and path in the engineering handoff. Research runs no build, binary or
  test.
- Q: Which "RC1 text" must still say method 8? → A: The manuscript and technical-report passages that describe RC1
  paired intervals (manuscript §6.4 and limitation 14; technical report RC1 statistics note), checked by a grep receipt
  at the comparison time; any place that labels an RC1 interval "method 10" is a finding.
- Q: What if MG-1129's goldens carry fewer than six decimals? → A: Compare research's values to MG-1129's at
  MG-1129's printed precision (half a unit in its last decimal) and say so in the row; the 0.00005 rule against the
  printed Table III value still applies to MG-1129 directly.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research reference values fixed before MG-1129 (Priority: P1)

**Why this priority**: the check is independent only if research's values are fixed before MG-1129's are seen.

**Independent Test**: The record lists all 18 Table III rows with the printed method-8 and method-10 limits (page
cited) and both research implementations' limits to six decimals; a re-run of the inline function reproduces them.

**Acceptance Scenarios**:

1. **Given** the 18 rows, **When** the research values are computed, **Then** method 8 matches 18/18 and method 10
   matches 17/18 printed rows within 0.00005, with row (1, 97, 1, 1) method 10 lower limit named as the print slip.
2. **Given** the two research implementations, **Then** they agree with each other to six decimals on every row and
   both methods.
3. **Given** the record, **Then** it states the commit at which the research values were fixed, earlier than the
   MG-1129 commit read in Story 2.

### User Story 2 - Row-by-row comparison with MG-1129 (Priority: P1)

**Why this priority**: it is the acceptance of the feature.

**Independent Test**: A comparison table with one row per Table III row: MG-1129 limits (from its committed goldens),
research limits, printed limits, absolute differences and a verdict per row.

**Acceptance Scenarios**:

1. **Given** MG-1129's committed goldens, **When** compared, **Then** every row's MG-1129 limits are within 0.00005 of
   the printed values (the slip row judged against research's value instead) and within 0.000001 of research's values
   (or half a unit of MG-1129's last decimal when its goldens carry fewer than six decimals).
2. **Given** a row where MG-1129 differs, **Then** the row says FAIL with the difference and a handoff item goes to
   engineering; research does not change its own values to match.
3. **Given** MG-1129's goldens lack a row, **Then** the row says "missing" and counts as not reproduced.

### User Story 3 - RC1 text still says method 8 (Priority: P2)

**Why this priority**: steer keeps RC1 on method 8; method 10 must not leak into RC1 labels.

**Independent Test**: A grep receipt over the manuscript and technical report lists every "method 8" and "method 10"
line with its context class (RC1 interval, post-RC1 line, definition).

**Acceptance Scenarios**:

1. **Given** the receipt, **Then** every RC1 paired interval is labelled method 8 and 0 RC1 intervals are labelled
   method 10.
2. **Given** a method-10 value shown beside an RC1 interval, **Then** it is labelled as a recomputation outside the RC1
   code (manuscript §6.4 wording) and does not count as a failure.

### Edge Cases

- Margin-zero tables (54, 0, 0, 0), (0, 30, 0, 0), (36, 14, 0, 0), (2, 98, 0, 0): phi = 0 in both methods.
- Negative phi rows (eh < fg) such as (2, 97, 1, 0): no correction; methods 8 and 10 equal.
- A zero cell with positive margins (35, 14, 0, 1): phi is not 0; methods differ.
- Floored numerator (1, 98, 0, 1): method-10 phi becomes 0.
- Zero-width method-8 interval (27, 0, 0, 27): method 10 is not zero-width.
- MG-1129 reports at z = 1.96 instead of 1.959964: b11 found every row the same to four digits; the comparison states
  the z used.
- MG-1129 clamps to [-1, 1]: harmless (only methods 1 and 2 can leave the range); stated, not a failure.
- MG-1129 is not recorded pass by the comparison time: the comparison waits; nothing is inferred from a branch.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research record MUST hold the check: `docs/lab/research-review-audit/rp208-method10-table3-check.md`.
- **FR-002**: The record MUST list all 18 Table III rows (e, f, g, h) with printed method-8 and method-10 limits and
  their page (pp. 2641-2642), marked "transcribed in b11; PDF not cached".
- **FR-003**: The record MUST give research's own limits and phi for methods 8 and 10 for every row to six decimals,
  at z = 1.959964 (the paper's tables), from code written from the p. 2639 definitions and importing no repository code,
  with the code text and its sha256.
- **FR-004**: The record MUST state the tolerance rule (0.00005 against printed; 0.000001 between implementations) and
  the slip-row rule before any MG-1129 value is read.
- **FR-005**: The record MUST state the commit at which the research values were fixed and the MG-1129 commit and paths
  later compared; the research commit must be earlier.
- **FR-006**: The comparison table MUST have one row per Table III row with MG-1129, research and printed values,
  differences and a verdict (PASS / FAIL / missing); filled only after MG-1129 is recorded pass after T6.
- **FR-007**: The record MUST give a grep receipt of "method 8" and "method 10" lines in `docs/lab/paper/manuscript.md`
  and `docs/lab/paper/technical-report.md`, each classed as RC1 interval, post-RC1 line, definition or history, and state the count of RC1 intervals labelled method 10
  (acceptance 0).
- **FR-008**: Research MUST NOT edit product code, tests, frozen or registered files, the RC1 text or MG-1129 goldens;
  differences go to `specs/rp-208-method-10-independent-check/handoff.md`.
- **FR-009**: Outcome-blind: no run folder, cells file, lane-log result field, rulings-2026-12-10.md or holdout path
  (every find or grep prunes it); no build, binary, token, ctest or provider call; no download.

### Key Entities

- **Table III row**: cells (e, f, g, h), printed m8 and m10 limits, page.
- **Research value**: limits and phi per method, implementation, code sha256, commit.
- **Comparison row**: MG-1129 limits, differences, z, verdict.
- **Text receipt line**: file, line, quoted words (under 15), class, verdict.

## Success Criteria *(mandatory)*

- **SC-001**: Research values reproduce 18/18 printed method-8 rows and 17/18 printed method-10 rows within 0.00005,
  with the one slip row named.
- **SC-002**: The two research implementations agree within 0.000001 on 36/36 row-method pairs.
- **SC-003**: At comparison time, 18/18 MG-1129 rows are PASS (or each FAIL is handed to engineering).
- **SC-004**: 0 RC1 paired intervals labelled method 10 in the RC1 text.

## Assumptions

- b11's transcription is accurate; a cached-PDF re-check is a separate blocked task.
- MG-1129 commits its goldens to the repository with a passing test log; research reads files only.
- Times are EST. The research lead commits this feature's files.
