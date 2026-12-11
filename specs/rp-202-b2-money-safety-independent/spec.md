# Feature Specification: B2 money-safety independent ST/RT proof (RP-202)

**Feature Directory**: `specs/rp-202-b2-money-safety-independent`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-202 (docs/lab/paper/ledger.json, bound 2026-12-10 from alloc-research.md, owner 18:05 EST
"Draft and bind tonight"; steer.md 844e3741f). Description block b147 (`docs/lab/research-review-audit/agents-1210b/
b147-specify-inputs.md`, RP-202). Independent proof that the money rules cannot overspend, kappa(S + H) + R <= Cap per pot
and the sum over pots <= 400,000,000 micro-USD, plus research review of the lead's exact-binary zero-send fixtures (steer
§9 list). Starting material: `agents-1210b/b98/part-3-money.md` (673d6cf73), design v6.5 §11, §13, §13.1-13.3
(`agents-1210b/b105/part-1-design-v6.5.md`, f8ed5578f), dispositions b140-F1/F2.

## Context

steer §9 (844e3741f): "B2 closes only with the lead's exact-binary Windows fixtures with zero sends (competing processes,
cap boundaries, crashes, partial writes, disk full, corrupt journal, killed child, price change, overflow, refusal vs
429) and an independent ST/RT proof. Until then NE6', F0b-3, F0 exit, registration and any prospective pilot stay
blocked." Design v6.5 §13 states the invariant and the transitions; §21 item 3 asks for "ST's written proof (numbered
lemmas, §25) of the conditional bound of §13"; §25 (Money group) requires "ST proof = numbered lemma list, each lemma re-run
by EL against a named fixture id with PASS".

**Terms**

- **Pot**: a funding pot of design v6.5 §13.1: pilot (40,000,000, containing V = 5,000,000), contingency X, dev D,
  evaluation E_avail = 400,000,000 - 40,000,000 - X - D. All amounts are integer micro-USD.
- **S, H, R, kappa, U, C, w_ue, B_ue**: as defined once in design v6.5 §13 and steer §9.
- **Transition**: reserve (block start), dispatch, settle, hold, release (block end), as in §13.
- **ST proof**: numbered lemmas, each with its premises, the design or steer line it relies on (file:line) and the fixture
  class that exercises it, written by a statistics reviewer who wrote neither MG-1079 003 nor MG-1152 nor design §13.
- **RT check**: a red-team review of the ST proof by a reviewer who wrote neither the proof, MG-1079 003 nor MG-1152,
  recorded as PASS or FAIL per lemma with line cites.
- **Fixture log**: a committed log of a zero-send fixture run on the exact candidate Windows binary (path, commit,
  sha256), produced by the engineering lead.

## Clarifications

### Session 2026-12-10

Autonomous run: every question resolved with the recommended default (reversible research-lead decision).

- Q: May the RP-202 feature agent write the ST proof? → A: Yes: it wrote neither MG-1079 003, MG-1152 nor the design
  §13 text, so it can act as ST. It cannot act as RT on its own proof; the RT check is marked "to be done by a non-writer
  reviewer".
- Q: Which fixture list is reviewed: steer §9's ten classes or design v6.5 §21 item 3's longer list? → A: Both: the
  table has the ten steer §9 classes as rows (the B2 closing set) and maps each §21 item 3 fixture to one of them or to
  an "additional" row, so nothing in §21 item 3 is dropped.
- Q: What if the proof needs a premise the design text does not state? → A: The proof states it as a named premise,
  marks it "not stated in v6.5" with the line it would amend, and a handoff goes to RP-190 (design owner) and the lead;
  the proof is conditional on it until then.
- Q: Does steer §9's "sum over pots <= 400,000,000" conflict with v6.5 §13's "sum over operating pots <= 400,000,000 - X"?
  → A: No; the proof shows both: operating pots hold <= 400,000,000 - X by the start rule, and X covers the one
  admissible table error, so the total stays <= 400,000,000.
- Q: Does the proof use a per-pair reservation (2U, F0 row 7) or the block as the containment level? → A: The block, as
  design v6.5 §13 and steer §9 ("Containment: at the block") state; the NE6' pair driver reserves blocks through the
  MG-1079 API (steer §6), so a pair's 2U lies inside its block's reservation. The proof notes this mapping in its
  contention and killed-child lemmas.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - ST proof of the money invariant (Priority: P1)

The research lead, the PM and the owner need a written, numbered proof that, under stated premises, no sequence of
transitions (including crashes, contention and held requests) can make the liability of any pot exceed its cap or the
total exceed 400,000,000 micro-USD.

**Why this priority**: B2 blocks NE6', F0b-3, F0 exit, registration and any pilot; the proof is the research half of B2
and needs no engineering output to write.

**Independent Test**: read the proof; each lemma has premises, a cite (file:line), the claim, the argument and the
fixture class that exercises it; the main theorem cites only lemmas and named premises.

**Acceptance Scenarios**:

1. **Given** design v6.5 §13 and steer §9, **When** the proof is written, **Then** it has a lemma for each transition
   (reserve, dispatch, settle, hold, release) showing the per-pot quantity never rises above its cap.
2. **Given** integer micro-USD with rounding, **When** the per-cell bound is proved, **Then** the rounding allowance
   (one micro-USD per admissible request, 144 at N = 3, 192 at N = 4) is shown to cover the rounding of every dispatch.
3. **Given** crashes, killed children, contention, partial writes, full disk, corrupt journal, overflow, price change and
   429, **When** the proof is written, **Then** each has a lemma or a named premise saying why the invariant still holds
   or the lane halts before a send.
4. **Given** a pricing-table error with ratio g, **When** the bound is proved, **Then** the excess is shown <= X for
   g <= g_max = 1 + X/max(20U, 2sU_dev, 16U_pilot, V), with the one-unchecked-block argument.

---

### User Story 2 - Fixture review table (Priority: P2)

Research needs one table with the ten steer §9 fixture classes, the evidence each must show, the lemma it exercises, and
columns for the lead's log (path, commit, sha256), sends count, reviewer and verdict.

**Why this priority**: closing B2 needs every class reviewed; the logs do not exist yet.

**Independent Test**: the table has 10 class rows plus the mapped §21 item 3 fixtures; every verdict is OPEN until a log
lands.

**Acceptance Scenarios**:

1. **Given** no fixture log yet, **When** the table is written, **Then** all 10 rows are OPEN with "log absent".
2. **Given** a landed log, **When** a non-writer reviews it, **Then** the row records path, commit, sha256, the count of
   provider sends (must be 0), the integer micro-USD amounts checked, and PASS or FAIL.

---

### User Story 3 - RT check and handoffs (Priority: P3)

An RT reviewer checks the proof; the lead gets the list of fixtures per lemma; RP-190 gets any premise not stated in v6.5.

**Independent Test**: the proof file has an RT section with one row per lemma and verdict cells "to be done by a non-writer
reviewer"; the handoff notes exist.

**Acceptance Scenarios**:

1. **Given** the proof, **When** the RT section is prepared, **Then** each lemma has a row with the cite and an empty
   verdict owned by a non-writer RT.

### Edge Cases

- A held (uncertain) request is never settled: it stays in H at w_ue forever; the proof must not need it to settle.
- A block halts mid-way (§11): its R is released only at block end; held requests keep their w_ue in H.
- A cell's committed amount must count held requests at w_ue (not only settled B_ue), or the per-cell bound fails; the
  proof states this as a premise and checks the design wording.
- The price changes between reservation and dispatch: the send must stop (study-level halt), never re-reserve.
- Two processes race for the last block capacity: only one start passes the check under the journal lock.
- Arithmetic overflow or a negative entry: the lane halts before dispatch.
- A 429 is booked provider-side and is never a spend refusal; its usage, if reported, settles normally.
- X is drawn once: any draw is a study-level halt, so g_max is never restated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The ST proof MUST be one document of numbered lemmas, each with premises, claim, argument, cite (file:line
  in design v6.5 or steer at 844e3741f) and the fixture class that exercises it.
- **FR-002**: The proof MUST cover every transition (reserve, dispatch, settle, hold, release) per pot and the global sum,
  with integer micro-USD and stated rounding direction (reservations and kappa products rounded up; returns rounded down).
- **FR-003**: The proof MUST state the premises it relies on (for example: w_ue is a proven upper bound of B_ue; kappa covers
  every priced class; the journal is durable and locked; billed-check cadence) and mark any premise not stated in v6.5.
- **FR-004**: The proof MUST cover the ten steer §9 classes (contention, cap edges, crashes, partial write, disk full,
  corrupt journal, killed child, price change, overflow, refusal vs 429) with a lemma or premise each.
- **FR-011**: The proof MUST use the block as the only containment level and state how pair-level holds (NE6') sit inside
  a block reservation.
- **FR-012**: Each lemma MUST name the fixture id or class that EL re-runs against it (design v6.5 §25 Money: "each lemma
  re-run by EL against a named fixture id with PASS"); the EL re-runs are blocked until the lead's fixtures exist and are
  recorded by a non-writer EL.
- **FR-013**: The proof MUST state what the 400,000,000 cap counts (provider usage charges before tax, design v6.5
  b140-F19) and that non-usage charges are outside it.
- **FR-005**: The proof MUST state the table-error bound with g_max and the one-unchecked-block argument, and show both
  "operating pots <= 400,000,000 - X" and "total <= 400,000,000".
- **FR-006**: The fixture review table MUST list the ten steer §9 classes, map every design v6.5 §21 item 3 fixture to a
  class or an additional row, and carry columns: evidence required, lemma, log (path, commit, sha256), sends, amounts
  integer (yes/no), reviewer, verdict, missing piece.
- **FR-007**: A fixture row MAY be PASS only with a committed log, sha256 recomputed equal, 0 provider sends in the log,
  all amounts integer micro-USD, and a reviewer who wrote neither the log nor MG-1079 003 nor MG-1152.
- **FR-008**: The RT check of the proof MUST be by a non-writer; the proof's writer records no RT verdict.
- **FR-009**: Engineering needs (fixtures, journal behaviour) MUST go to the lead as a handoff note; design-text gaps to
  RP-190 as a handoff; research edits no src/, tests/, tools/, scripts/, CMake, MG specs/ or design v6.x files.
- **FR-010**: Outcome-blind: no RC1 or lane result, cells file, MidiGenesis-out folder or rulings file is read; searches
  prune the holdout folder; no money is spent and no provider is called.

### Key Entities

- **Lemma**: number, premises, claim, argument, cite, fixture class, RT verdict.
- **Premise**: id, statement, source (cite) or "not stated in v6.5", owner of the evidence.
- **Fixture row**: class, evidence required, lemma, log path/commit/sha256, sends, integer amounts, reviewer, verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The proof covers 5/5 transitions and 10/10 steer §9 classes (each mapped to a lemma or premise).
- **SC-002**: Every lemma has a file:line cite (count of lemmas without a cite = 0).
- **SC-003**: The fixture table has 10 class rows; 100% of the §21 item 3 fixtures are mapped.
- **SC-004**: Final ledger state: the proof has an RT PASS with line cites and every class has a named passing log with
  0 sends, or the row stays OPEN naming the missing piece.
- **SC-005**: 0 product, frozen or design files changed by this feature.

## Assumptions

- Design v6.5 §13 is the governing money text until RP-190's H1 lock; if it changes, the proof is re-checked with a
  dated note.
- The ST role is taken by the RP-202 feature agent (non-writer of MG-1079 003, MG-1152 and design §13).
- Deliverables live in `docs/lab/research-review-audit/rp-202/`.
- N = 3 (owner 17:50 EST, b136); N = 4 numbers are given beside it for Appendix Z.
