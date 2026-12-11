# Feature Specification: B1 study-method closure (CR-15) (RP-201)

**Feature Directory**: `specs/rp-201-b1-study-method-closure`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-201 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"; steer.md 844e3741f). Description block b147 (`docs/lab/research-review-audit/agents-1210b/
b147-specify-inputs.md`, RP-201). Close CR-15 / B1 on all five items of steer §8: (1) the lead's both-arm F0b-4
synthetic ceiling receipt with G1 <= 4/40 per arm, RT-reviewed; (2) ST's independent re-run of d*; (3) the same-ceiling
mock (GEN G6); (4) the decision-table hash; (5) the owner floor record. Starting material: d* code and output
`agents-1210b/b103/dstar_r12.py`, `dstar_r12_output.txt` (6470ba5b5), the d* lemma in `agents-1210b/b113/st-check-v6.1.md`
(0be704f28), design v6.5 §1, §12, §16, §21, §23a, §25 (f8ed5578f).

## Context

steer §8: "B1, study method: open. It closes only with all of" the five items above. The at-cap estimand d* is the
difference of qualified shares when each arm runs its assigned workflow under the same ceiling C; d is the nominal
(uncapped) difference. b113's lemma proves |d* - d| <= max(t_GEN, t_P+) (the larger arm's cap-stop share) when stopped
runs share the unstopped prefix. b103's Monte Carlo grid (120 scenarios, n = 60,000 pairs each, seed 20261210) found
d* - d in [-0.046, +0.011] on the 30 rows where G1 held. Design v6.5 §25 (Guards) states the ST acceptance literal:
"abs(dstar_ST - dstar_r12) <= 0.005 on each of the 120 b103 scenarios".

**Terms**

- **Item k**: one of the five B1 closure items of steer §8, numbered as there.
- **Receipt hash**: sha256 of the committed file that evidences an item (receipt, report, record, or the H1 value).
- **ST re-run**: an independent recomputation of d* (and d, the cap-stop shares, and d* - d) for the 120 b103 scenarios
  by a statistics reviewer who wrote neither `dstar_r12.py` nor MG-1079 003 nor MG-1152, with code that shares nothing
  with b103 or b98.
- **Non-writer reviewer (RT/ST)**: a reviewer who wrote neither the item under review nor MG-1079 003 nor MG-1152.
- **Pricing**: the F0b-4 price receipt (design v6.5 §23a F6/F8 inputs). "Before pricing" compares commit timestamps.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: Is d* in the ST re-run computed by simulation or exactly? → A: Exactly (numerical integration of the bivariate
  normal), because under b103's model d* depends only on each arm's marginal (Z_a, cost latent) pair; an exact value
  removes the ST side's Monte Carlo error, so any difference from b103 is b103's sampling error.
- Q: What if the ST re-run meets the lemma bound but not the 0.005 per-scenario literal of v6.5 §25? → A: The item
  stays OPEN; the ST report states the rows over 0.005 with b103's Monte Carlo standard error for each, and a handoff
  to RP-190 (design text owner) proposes a corrected literal. The ST does not edit the design or b103.
- Q: Who reviews the ST re-run itself? → A: An RT reviewer who did not write it; until then the item's review cell reads
  "to be done by a non-writer reviewer".
- Q: What counts as item 5's receipt? → A: The committed RP-191 floor and funding-trigger record (its sha256), whose
  floor literal (2026-12-10 14:58 EST) must predate the F0b-4 receipt timestamp.
- Q: Are G1 rows picked by the exact cap shares or by b103's Monte Carlo shares? → A: By the exact shares (both
  <= 0.10); the report also lists any row whose G1 class differs from b103's flag.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - ST independent d* re-run (Priority: P1)

The research lead needs an independent statistics re-run of d* over the 120 b103 scenarios, with new code, that states
whether the lemma bound holds exactly, whether the G1 rows stay within 0.046, and how each scenario compares with b103's
value under the 0.005 literal.

**Why this priority**: it is the only B1 item research can complete without engineering output; it also tests the
acceptance literal that every later reviewer will apply.

**Independent Test**: run the ST script with `python -I` from its folder; the output lists 120 rows and a summary with
the count of rows within 0.005, the maximum |d* - d| on G1 rows, and the lemma check.

**Acceptance Scenarios**:

1. **Given** b103's scenario parameters, **When** the ST script runs, **Then** it reads b103's output only to take the
   parameters and b103's d*, cT, cP columns, and prints 120 rows with exact d*, d, cap shares and the difference from b103.
2. **Given** exact values, **When** the lemma is checked, **Then** |d* - d| <= max(c_T, c_P) holds on 120/120 rows
   with no tolerance.
3. **Given** the rows where both exact cap shares are <= 0.10 (G1), **When** summarised, **Then** the report states the
   maximum |d* - d| and compares it with 0.046.
4. **Given** the 0.005 literal, **When** compared, **Then** the report states the count of rows within 0.005, each row
   over it with b103's Monte Carlo standard error, and a verdict on the literal.

---

### User Story 2 - Five-item closure table (Priority: P2)

The research lead and the PM need one table of the five B1 items, each with its evidence path, receipt hash, reviewer,
and status, so B1 closes only when 5/5 carry a receipt hash and a non-writer review.

**Why this priority**: it is the closure record; four items wait on engineering, RP-190 or RP-191.

**Independent Test**: the table has 5 rows; every row has a status; a row is CLOSED only with a receipt hash and a
non-writer reviewer.

**Acceptance Scenarios**:

1. **Given** no engineering receipts, **When** the table is written, **Then** items 1, 3 are OPEN naming MG-1152 and
   MG-1147, item 4 OPEN naming the H1 lock (RP-190), item 5 OPEN naming the RP-191 record.
2. **Given** the ST re-run, **When** item 2 is entered, **Then** its receipt hash is the sha256 of the ST output file
   and its status follows the US1 verdict (OPEN if the 0.005 literal fails).
3. **Given** item 1, **When** the receipt lands, **Then** the table records G1 counts per arm (<= 4/40 each), the
   denominator and domain commit timestamps, the F0b-4 price receipt timestamp, and the comparison "before pricing".

---

### User Story 3 - Handoffs (Priority: P3)

Engineering needs to know exactly what items 1 and 3 must deliver; RP-190 needs the ST finding on the 0.005 literal.

**Independent Test**: a handoff note names MG-1152 and MG-1147 deliverables and the RP-190 proposal with its evidence.

**Acceptance Scenarios**:

1. **Given** the closure table, **When** the handoff is written, **Then** each engineering-owned item names the receipt
   file, its fields and the comparator it is judged on.

### Edge Cases

- G1 passes in one arm and fails in the other: item 1 is not met (steer §8: "in each arm").
- The denominator (40 initiated paths per arm) or the domain (dev-stream briefs, profile rule) is committed after the
  price receipt: item 1 fails the "before pricing" condition even if the counts pass.
- Two G1 receipts exist (at most 2 C_k per §14.1): each is recorded; item 1 uses the one at the chosen C.
- The H1 hash changes after a design edit: item 4 records the final H1 only; earlier values are listed as superseded.
- b103's output is re-generated with a different seed or n: the ST comparison is re-run against the new file; the old
  comparison stays as a dated superseded line.
- The ST re-run finds a lemma violation on an exact row: that is a design-level failure; item 2 is FAIL, not OPEN.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ST re-run MUST use new code (standard library only, `python -I`) that imports and copies nothing from
  b103 `dstar_r12.py`, b98 `stats_r8.py` or b113 `st_check.py`; it MAY read `dstar_r12_output.txt` as data.
- **FR-002**: The ST re-run MUST compute, for each of the 120 scenarios: d = pT - pP, exact d*, exact c_T and c_P,
  d* - d, |d*_ST - d*_b103|, and b103's Monte Carlo standard error of its d* estimate at n = 60,000. "Exact" means
  numerical integration whose self-check error is <= 1e-6 (reported in the output).
- **FR-003**: The ST report MUST state: (a) lemma |d* - d| <= max(c_T, c_P) on 120/120 rows; (b) max |d* - d| over G1
  rows (both exact cap shares <= 0.10) against 0.046, and rows whose G1 class differs from b103's flag; (c) the count of rows with |d*_ST - d*_b103| <= 0.005 and the
  rows above it; (d) a verdict on the v6.5 §25 literal: PASS only if 120/120 rows are within 0.005.
- **FR-004**: The closure table MUST list the 5 items of steer §8 with: evidence path, receipt hash (sha256), commit,
  reviewer role, reviewer, status (OPEN, CLOSED, FAIL) and missing piece.
- **FR-005**: An item MAY be CLOSED only with a receipt hash of a committed file and a non-writer reviewer's PASS; the
  writer of this feature records no PASS on anything it wrote.
- **FR-006**: Item 1 MUST record per-arm G1 counts (stops of 40), the denominator and domain commit timestamps and the
  F0b-4 price receipt timestamp, and is met only if both arms are <= 4/40 and both timestamps precede pricing.
- **FR-007**: Engineering deliverables (MG-1152 B1 receipt, MG-1147 G6 mock) MUST be requested by a handoff note in the
  spec folder; research changes no src/, tests/, tools/, scripts/, CMake or MG specs/.
- **FR-008**: A finding against the design text (for example the 0.005 literal) MUST go to RP-190 as a handoff with
  evidence; the design v6.x files, b103 and b113 files MUST NOT be edited.
- **FR-010**: Item 3 is met only by a committed MG-1147 (GEN G6) mock receipt showing the same ceiling C in both arms
  and a complete mock F16 (16 of 16 windows; 15 of 16 is not complete, steer §6), zero sends, RT-reviewed.
- **FR-011**: Item 4 is met only by the logged H1 value (sha256 of the design file from line 1 up to "## Appendix Z",
  at the H1 commit, design v6.5 §23a) with 0 OWED or non-literal cells, committed before the F0b-4 price receipt.
- **FR-012**: Item 5 is met only by the committed RP-191 record (its sha256) quoting the owner floor of 2026-12-10
  14:58 EST, with a commit time before the F0b-4 receipt timestamp.
- **FR-009**: Outcome-blind: no RC1 or lane result, cells file, MidiGenesis-out folder or rulings file is read; searches
  prune the holdout folder; no money is spent and no provider is called.

### Key Entities

- **B1 item**: number (1-5), name, evidence path, receipt hash, commit, reviewer role, reviewer, status, missing piece.
- **ST scenario row**: parameters (pT, pP, r, rhoT, rhoP, mT, mP), d, d*_ST, c_T, c_P, d*_b103, difference, MC SE, flags
  (G1, lemma ok, within 0.005).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The ST output has 120 rows; the lemma holds on 120/120 rows with exact values.
- **SC-002**: The ST report states the G1-row maximum |d* - d| and whether it is <= 0.046 (and <= the larger cap share
  on every G1 row).
- **SC-003**: The ST report states the count within 0.005 (out of 120) and the verdict on the literal; any row over
  0.005 is listed with its b103 MC standard error.
- **SC-004**: The closure table has 5/5 rows with a status; at the end of the ledger feature, 5/5 rows carry a receipt
  hash and a non-writer PASS (ledger acceptance), or each OPEN row names its missing piece.
- **SC-005**: 0 files outside `docs/lab/research-review-audit/rp-201/` and this spec folder change; 0 frozen files change.

## Assumptions

- b103's model: Gaussian copula, cost lognormal with s = 0.55, ceiling C = 1, Q = 0 on a capped song (b103 docstring).
- The scenario parameters are read from `dstar_r12_output.txt` rows (7 parameter columns), which matches the loops in
  `dstar_r12.py` (2 x 3 x 5 x 4 = 120).
- The ST role here is taken by the RP-201 feature agent, which did not write b103, b113, MG-1079 003 or MG-1152.
- Deliverables live in `docs/lab/research-review-audit/rp-201/`.
- Predecessors RP-190 (design text) and RP-191 (floor record) are research features running in parallel; their outputs
  are cited when committed.
