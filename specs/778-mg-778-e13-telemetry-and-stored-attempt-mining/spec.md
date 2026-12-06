# Feature Specification: E13 telemetry and stored-attempt mining

**Feature Branch**: `feat/mg-776-786-evidence-pipeline`

**Created**: 2026-12-05

**Status**: Draft (pre-built before MG-769)

**Input**: MG-778 (R6-046), theme T9 (Telemetry and budget); kind experiment; cost offline. Runs the preregistered entry
E13 (docs/lab/round6/experiments-r6.md#e13, entry sha256
`bf89e44d966dcafaa32fd6660456628da0fd5e62c173f64f791d7c962201a429`) unchanged. Informs paper reasons C12-R1, C12-R3,
C11-R4, C11-R3 (inventory.md); moves no claim reason (evidence weight census).

## Divergence note

Pre-built before MG-769 (evidence build freeze) under the owner's schedule rule 1 (2026-12-05): MG-769 is the only
predecessor that has not passed. Specify..implement ran and the named tests pass on development fixtures (a synthetic
recorded-call corpus in planted roots and the slot's Release binaries; dry runs, never of record). Pass needs the
frozen-build run after MG-769: the registered E13 run on the R6-230 evidence build and its result
docs/lab/engineering/rounds/round6/results/E-13/result.md, in bulk through MG-786 where possible.

## Why

The paper's telemetry claims (C11, C12) cite how often recorded provider calls hit the token cap, were refused or came
back malformed. Those figures must come from one deduplicated census of the recorded calls, not from hand counts, so a
cap hit can neither be counted twice nor dropped.

**Who**: the engineering agent running the experiment and the research lead reading its result.

## Clarifications

### Session 2026-12-05

- Q: Are raw transcripts used? → A: Not used; counts only.
- Q: Does E13 have its own parser? → A: No: E13 reads the recorded records only through the one R6-220 loader; a test fails if E13 code opens an evidence file directly.
- Q: Does E13 repeat the repair-turn funnel? → A: No: E58 part 3 owns it; E13 does not repeat it.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD; LLM evidence only from recorded data labelled with model and date; the mock arm is a pipeline check.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The census answers E13's question (Priority: P1)

The agent runs E13 through the preregistered runner. The result states, per provider and call class, the share of
recorded calls whose stop reason is the token cap (primary), the refusal and malformed-reply counts, the stop-reason
table, the descriptive cost table (input and output tokens, USD as recorded, wall time median and total), the share of
records without complete usage, the red-team item RT-C12-1 verdict, and the field completeness of the R6-043 audit
export on its mock fixture. Every figure is labelled with the recorded model and date.

**Why this priority**: this is the experiment's question.

**Independent Test**: `research.r6_e13` runs E13 on a planted root holding the real E13 entry and a synthetic recorded
corpus with known counts.

**Acceptance Scenarios**:

1. **Given** a recorded corpus with known cap hits, refusals, malformed replies and stop reasons, **When** E13 runs,
   **Then** every count in the result equals the planted count, the primary estimate is the pooled cap-hit share and
   the outcome is `support` with counts and proportions only (no interval, no p).
2. **Given** the mock audit fixture and the studio CLI, **When** E13 runs, **Then** the audit export arm reports each
   exported field's completeness over the exported calls, reached only through `studio audit export`.
3. **Given** a checkout where the recorded sources are absent (local-only evidence), **When** E13 runs, **Then** the
   outcome is `not_estimable` with the reason and a coverage table naming each absent source; nothing is invented.
4. **Given** a call class with fewer than 5 recorded calls, **When** E13 runs, **Then** the class is listed with its
   count under `too_few` (the entry's null rule) and its share is still reported.
5. **Given** a corpus in which no call record has a result, **When** E13 runs, **Then** the outcome is `null` (too few
   records: the primary share is undefined) with the counts reported.

---

### User Story 2 - One record set, read only through the loader (Priority: P1)

**Why this priority**: the falsifier is a cap hit missing from the table; one reader and a parity check prevent it.

**Independent Test**: `research.r6_e13_loader_parity`.

**Acceptance Scenarios**:

1. **Given** the synthetic corpus, **When** E13 runs, **Then** its per-source, per-kind record counts equal the
   loader's source census exactly and the result records `census_parity: true`.
2. **Given** a classification that drops one record, **When** the parity check runs, **Then** the difference is named
   and the outcome is `contrary` (the falsifier).
3. **Given** the E13 analysis code, **When** the scan runs, **Then** it opens no file and names no evidence path:
   every record comes from the R6-220 loader; a planted file read is detected.

### Edge Cases

- A record without a provider or call class is counted under `-`, never dropped.
- A call without a result (no stop reason) is counted in the denominator of "calls" but not of "calls with a result";
  the primary share uses calls with a result.
- No studio binaries (dry run without `--dev-bin`): the audit export arm is listed as not run in the coverage table;
  the census still runs.
- The paper's stated figures: compared when a figures file is provided beside the analysis; otherwise the result says
  the comparison was not made (no silent pass); a provided figure that differs from the census makes the outcome
  `contrary` (the falsifier) and is named.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: E13 MUST read recorded records only through the R6-220 loader; its code MUST open no evidence file.
- **FR-002**: The result MUST give, per provider and call class, calls, calls with a result, cap stops, the cap-hit
  share, refusals, malformed replies and the stop-reason table; per provider the RT-C12-1 verdict.
- **FR-003**: The result MUST give per provider and arm input and output tokens, USD as recorded and wall time (median
  and total), and the share of records without complete usage, from recorded metadata only.
- **FR-004**: Per-source, per-kind counts of the result MUST equal the loader's census; any difference MUST be named and
  make the outcome `contrary`.
- **FR-005**: Counts and proportions only: no interval and no inferential p (census of a frozen set); the primary's
  MDE is stated as not applicable.
- **FR-006**: Missing recorded sources MUST give `not_estimable` with the reason and a coverage table.
- **FR-007**: The audit export arm MUST run `studio audit export` on the committed mock fixture and report field
  completeness; it writes no file (dry run).
- **FR-009**: Classification MUST use only recorded fields: a cap hit is a recorded stop reason `max_tokens` or
  `length`; a refusal is a recorded stop reason `refusal` or status `refused`; a malformed reply is a record the loader
  grades unusable or file-mismatched, or a recorded status beginning with `invalid`, `malformed` or `parse`; usage is
  incomplete when input or output tokens are not recorded. The raw stop-reason table is reported beside them.
- **FR-010**: Only pre-declared technical failures (a studio CLI crash with its exit code, a timeout) are excluded;
  every exclusion is counted and listed in the attempt log; no exclusion depends on a metric value.
- **FR-011**: Outcome: `not_estimable` (sources absent), `contrary` (parity or paper-figure difference), `null` (no call
  record with a result), otherwise `support`.
- **FR-008**: No provider contact, 0 USD, no raw transcript, prompt or reply text and no request id in the result (counts only); mg_core untouched.

### Key Entities

- **Call class**: the record kind and arm (for example `call:claude-tools`, `cell:A4`, `stage:qwen`).
- **E13 result**: outcome, primary (pooled cap-hit share, per provider and class table), secondaries, census parity,
  coverage.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of planted cap hits, refusals and malformed replies appear in the result with their planted counts.
- **SC-002**: Per-source counts equal the census in 100% of sources; a planted drop is reported in 1 of 1 cases.
- **SC-003**: 0 files opened by the E13 analysis outside the loader and the studio CLI.
- **SC-004**: `research.r6_e13` and `research.r6_e13_loader_parity` pass.

## Assumptions

- The recorded sources (.autonomy/evidence) are local only; on a checkout without them E13 is `not_estimable`.
- The repair-turn funnel is E58 part 3 and is not repeated.
- Before MG-769 only dry runs exist; the run of record needs the evidence build.
