# Feature Specification: Step allowance and wait bound in the plan precheck, section order in the form check, scope statement and truncation counts (MG-2648)

**Feature Branch**: `feat/spec-ahead-1` (spec directory `2648-mg-2648-extends-mg-678-requested-form-completion-check-cap-hit-count`)
**Created**: 2026-12-22
**Status**: Draft
**Input**: MG-2648 (R8-375; unit R-IDEA-30734), a rule-8 addition to the passed MG-678 requested-form completion
check, cap-hit counters and retry alignment, started under owner decisions 311 and 323. AC-1: precheck a plan's total
step allowance and bound its wall wait independently, including late cancellation accounting. AC-2: a count/length
report alone is insufficient when a wrong form has the same number of sections (RR10-0012). AC-3: the MG-678 form and
cap checks are narrower than human-referenced soft-band responses, and genre soft ranges are not owned by MG-678
(codex-wave-027:24). AC-4: truncation (max-token stop) per call class is counted and asserted (R-IDEA-30558).

## Clarifications

### Session 2026-12-22

Autonomous run (spec-ahead agent): documented reversible defaults under the owner's standing authorization, not owner
approvals.

- Q: Does the step allowance count automatic rate-limit retries? → A: No; it counts the plan's first-try calls. The
  worst case with retries (calls x (1 + the retry limit)) is shown as information, because retries happen only on rate
  limits and are already bounded by MG-678's retry limit.
- Q: In what unit is the wait bound given, and what is its range? → A: Milliseconds, 1..86,400,000 (one day); absent or
  0 means no wait check; outside the range is refused with `budget.plan_invalid`.
- Q: How is a late cancellation recognised in the ledger? → A: A sent attempt whose send ended with a cancellation
  failure (the request was already handed to the provider). The ledger marks such an attempt `late_cancel`; MG-678
  already charges it at its worst case when no usage was reported, so only the mark and the count are new.
- Q: How does section order treat songs with a different section count? → A: Order compares positions up to the
  shorter list; it is `missing` only when a compared position differs. A count difference alone is the existing
  sections field's finding, so the two findings never double-report the same fault.
- Q: Which answers count as truncated? → A: Every sent attempt whose response carries the max-tokens stop reason,
  whether or not the answer was usable (MG-1293 no-answer length stops included). An answer with no reported stop
  reason counts as `stop_unknown`, never as truncated.

### Session 2026-12-23

Independent reader's repair (reader acc0, 2026-12-23), recorded as the answer of this autonomous run.

- Q: Does the MG-678 cap-hit output alone also carry the scope statement? → A: No; the combined counters output carries
  the statement; the MG-678 cap-hit output alone is unchanged (FR-007, US3 AS2).

## Background

MG-678 added three budget measurements: cap hits per call class, a plan precheck that compares a multi-call plan's
worst case with the role's share of what remains, and a requested-form check that compares a normally ended song with
the brief on sections (count and bars per section), length and tempo. Four gaps remain:

- The precheck only compares token, request and cost shares. It does not check how many calls the step itself may make
  (its step allowance), and it says nothing about how long the plan must wait: with a requests-per-minute pace a long
  plan waits minutes before its last call. A plan can pass the share check and still be cut midway by the step limit or
  run far beyond the time a person is prepared to wait. Calls that were cancelled late (after the request was already
  handed to the provider) must count as used, or the remaining share is overstated.
- The form check passes a song whose sections have the right count and bars but the wrong order or kind (brief
  verse-chorus-verse-chorus, song chorus-verse-chorus-verse): the instrument already computes a per-section label match,
  but the form check ignores it.
- The form check reports `complete` without saying what it does not judge. It checks the brief exactly; it is not a
  comparison with human-referenced soft bands, and genre soft ranges belong to other features. A reader can take
  `complete` for "a good song of this genre".
- Truncated answers (the provider stopped at the maximum token count) are not counted per call class, so a budget that
  is too tight for one role shows up only as worse music, not as a number.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A plan is checked against its step allowance and its wait bound, separately (Priority: P1)

Before a role starts a plan of N calls, the precheck answers three separate questions, each with its own verdict:
does the plan fit the role's share (MG-678, unchanged), does it fit the step's call allowance, and does its unavoidable
waiting (the local pace between calls) fit the wait bound the person set. A refusal names every failed check; a pass on
one never hides a failure on another. Nothing is sent.

**Why this priority**: AC-1; today a plan inside its share can still be stopped midway or wait far longer than allowed.

**Independent Test**: planted limits where each check fails alone, all fail together and none fail; the mock provider
is never called.

**Acceptance Scenarios**:

1. **Given** a step allowance of 4 calls and a plan of 5 calls within its share, **When** prechecked, **Then** it is
   refused with `budget.plan_over_steps` (allowance 4, plan 5) and the share lines are all within.
2. **Given** a pace of 6 requests per minute, a wait bound of 30 seconds and a plan of 5 calls, **When** prechecked,
   **Then** the unavoidable wait is 40 seconds ((5 - 1) x 10 s) and the plan is refused with
   `budget.plan_wait_over_bound` (bound 30 s, wait 40 s), while the step and share checks show their own verdicts.
3. **Given** a plan that fails share, steps and wait at once, **When** prechecked, **Then** the refusal names all three.
4. **Given** earlier attempts of the session that were cancelled after their request was handed over, **When**
   prechecked, **Then** they count as used at their worst case, the report shows how many late-cancelled attempts are
   included, and attempts cancelled before sending count nothing.
5. **Given** no step allowance and no wait bound (the MG-678 call), **When** prechecked, **Then** the result equals the
   MG-678 result (old route) and the existing MG-678 test passes unchanged.
6. **Given** a step allowance, a wait bound and a share that the plan all fits, **When** prechecked, **Then** it is
   admitted and the report shows all three verdicts as within.

---

### User Story 2 - A wrong section order is not reported as a complete form (Priority: P1)

The brief asks for verse, chorus, verse, chorus (8 bars each). The song delivers chorus, verse, chorus, verse (8 bars
each). The form check reports `incomplete` with a section-order finding naming the first position where the kinds
differ, even though count, bars and length match.

**Why this priority**: AC-2; count and length alone accept the wrong form.

**Independent Test**: planted brief and songs: right order; swapped order with equal count and bars; brief without
section labels.

**Acceptance Scenarios**:

1. **Given** the swapped song, **When** checked, **Then** the status is `incomplete`, sections, length and tempo stay
   `delivered`, and section order is `missing` with requested `verse,chorus,verse,chorus` and delivered
   `chorus,verse,chorus,verse` (first difference at position 1).
2. **Given** labels that differ only in letter case or surrounding spaces, **When** checked, **Then** order is
   `delivered`.
3. **Given** a brief whose sections carry no labels, **When** checked, **Then** order is `not_stated` and does not make
   the form incomplete.

---

### User Story 3 - The form report says what it does not judge (Priority: P2)

Every form result carries a fixed scope statement: it checks the brief's own sections, order, length and tempo exactly;
it does not compare with human-referenced soft bands and does not judge genre soft ranges, which belong to other
features. The budget counters carry the same kind of statement: they count events, they do not judge quality.

**Why this priority**: AC-3; prevents `complete` being read as a quality or genre verdict.

**Independent Test**: every result (complete, incomplete, not_checked) and the counter output carry the statement with
its fixed items.

**Acceptance Scenarios**:

1. **Given** any form result, **When** it is produced, **Then** it lists `checks` (sections, section_order, length,
   tempo) and `not_established` (human-referenced soft bands, genre soft ranges, musical quality).
2. **Given** the combined counters output (cap hits and stop counts), **When** read, **Then** it states that counts are
   events, not quality; the MG-678 cap-hit output alone stays exactly as before.

---

### User Story 4 - Truncated answers are counted per call class (Priority: P2)

Every sent attempt whose answer stopped at the maximum token count is counted for its call class: truncations and
attempts. An experiment runner reads, for example, `critic: 3 of 10 answers truncated`.

**Why this priority**: AC-4; a too-tight output budget becomes a number.

**Independent Test**: mock replies with max-token stops, normal ends, unknown stop reasons and refusals across classes;
the counts match exactly.

**Acceptance Scenarios**:

1. **Given** 10 `critic` attempts of which 3 end with a max-token stop, **When** counters are read, **Then** `critic`
   shows 3 truncations of 10 sent attempts.
2. **Given** an attempt refused before sending, **When** counters are read, **Then** it counts in neither number.
3. **Given** an attempt with no stop reason reported, **When** counted, **Then** it is a sent attempt and
   `stop_unknown` is incremented, never a truncation.
4. **Given** an attempt that is both a cap hit and truncated, **When** counted, **Then** it appears in both counters.

### Edge Cases

- Step allowance 0 or absent: no step check (old route); a negative allowance is refused with `budget.plan_invalid`.
- Wait bound absent or pace off: no wait check; a plan of one call never waits.
- Rate-limit retry waits cannot be known before the plan runs: the report shows their worst case (calls x retries x
  the longest retry wait) as information with `may_exceed` when it would pass the bound, but only the pace wait refuses.
- A plan of zero calls is admitted by every check.
- A song with more or fewer sections than the brief: order compares the common prefix and also reports the count
  difference through the existing sections field.
- Unlabelled call class: counted under `unlabelled`, as MG-678.
- Mock providers: counted like any provider in tests; never presented as a real model's result.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan precheck MUST accept an optional step allowance (maximum first-try calls of the step) and refuse
  with `budget.plan_over_steps` when the plan has more calls; the line shows allowance and plan calls and, as
  information, the worst case with automatic rate-limit retries.
- **FR-002**: The plan precheck MUST accept an optional wait bound in milliseconds (1..86,400,000; 0 or absent = no
  check; else `budget.plan_invalid`) and refuse with `budget.plan_wait_over_bound` when
  the unavoidable pace wait, (calls - 1) x ceil(60,000 / requests per minute) ms, exceeds it; the retry-wait worst case
  is reported as information only.
- **FR-003**: Share, step and wait verdicts MUST be computed and reported independently; the gate MUST name every
  failed check and send nothing.
- **FR-004**: The ledger MUST mark a sent attempt whose send ended by a cancellation as a late cancel; the precheck's
  used totals MUST include such attempts at their charge (their worst case when no usage was reported) and MUST report
  their count in the result (in its JSON when bounds are given, so the MG-678 JSON of an unbounded call is unchanged); attempts cancelled before sending MUST count nothing.
- **FR-005**: The requested-form check MUST add a section-order finding that compares the brief's section labels with
  the delivered sections' labels position by position up to the shorter list, ignoring letter case and surrounding
  spaces, with status
  `delivered`, `missing` (first differing position, requested and delivered orders) or `not_stated` (no labels in the
  brief); `missing` makes the form `incomplete`.
- **FR-006**: The section-order finding MUST NOT change the existing three fields or their order (sections, length,
  tempo); it is reported beside them, so MG-678 results and tests stay unchanged where order matches or is not stated.
- **FR-007**: Every form result and the combined counters output MUST carry a fixed scope statement: what is checked and
  what is not established (human-referenced soft bands, genre soft ranges, musical quality); the MG-678 cap-hit output
  alone is unchanged.
- **FR-008**: The budget ledger MUST count, per call class, sent attempts, truncations (stop reason max tokens, usable answer or not) and
  stop-unknown answers (no stop reason reported), readable as data and as JSON with sorted keys, labels and counts only.
- **FR-009**: The MG-678 retry rule MUST stay unchanged (no automatic resend of uncertain or ambiguous failures);
  nothing in this feature sends, retries or switches provider.
- **FR-010**: All of this stays in the Qt-free, network-free core; reports hold labels, numbers and field values only
  (no prompt text, response text, credentials or paths); tests use mock providers and planted songs only, with zero
  outbound connections; no CLI command, exit code or GUI part is added.

### Key Entities

- **Step line**: allowance, plan calls, retry worst case, over.
- **Wait line**: bound, pace wait, retry-wait worst case, over, may_exceed.
- **Late cancellation**: a sent attempt whose send ended by a cancel; counted in used totals.
- **Section-order finding**: status, requested order, delivered order, first difference.
- **Scope statement**: checks and not_established items.
- **Truncation counter**: per call class sent, truncations, stop_unknown.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In every planted precheck case the share, step and wait verdicts match the expected three verdicts, and
  the mock provider is called 0 times.
- **SC-002**: Late-cancelled attempts are counted in used totals in 100% of planted cases; pre-send cancels in 0%.
- **SC-003**: The swapped-order song is `incomplete` with exactly the order finding flagged; the right-order song is
  `complete`.
- **SC-004**: 100% of form results and counter outputs carry the scope statement.
- **SC-005**: Truncation counts equal the planted max-token stops exactly per class (0 extra, 0 missing).
- **SC-006**: `core.r6_cap_hits`, `core.r6_plan_budget_precheck` and `core.r6_requested_form` pass unchanged.

## Traceability

- AC-1 -> User Story 1, FR-001..FR-004, SC-001, SC-002. AC-2 -> User Story 2, FR-005, FR-006, SC-003.
  AC-3 -> User Story 3, FR-007, SC-004. AC-4 -> User Story 4, FR-008, SC-005. Old route -> FR-006, FR-009, SC-006.

## Assumptions

- "Step allowance" is supplied by the caller (for example the task's call budget); the precheck does not look it up.
- "Wall wait" means the waiting the budget layer itself imposes (pace and retry waits), not provider latency, which
  cannot be known before sending.
- Section labels come from the brief's section targets and the delivered song's sections, as the MG-668 instrument
  already reads them.
- Human-referenced soft bands and genre soft ranges stay owned by the CHART and genre features; this feature only
  states that it does not judge them.
