# Feature Specification: P5 and MG-1101 probe protocol check (RP-204, CR-24)

**Feature Directory**: `specs/rp-204-p5-mg-1101-probe`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-204 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §10 "Lanes" row; closure register CR-24 at 93335f23b). Description block:
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-204). P5 protocol for cost and process only,
with the MG-1101 probe's funding stated inside P5's 5 USD; GO needs the driver sha and a passing no-send test.

## Context

P5 is the five-dollar cost and API pilot on key 5 (optimised stream, build v2 65bcd68d7), run after lane O and before
P2. The lead wrote and committed the P5 protocol (`docs/lab/engineering/runs/p5-protocol.md`, main beedadd2d, 18:01 EST;
deviation item 56). The lead owns the protocol file, the driver and the no-send test. Research rules on GO (commit
4ad6ce480 "rulings 112": package verified against main; GO on the driver sha plus a passing no-send test).

This feature is research's written, outcome-blind check of that package against CR-24 and its acceptance line. It does
not rewrite the lead's protocol (one home per file), it does not run the driver or the test, and it reads no P5 output.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Where does research's check record live, given the protocol is lead-owned? → A: One research file,
  `docs/lab/research-review-audit/lanes/p5-check.md`; it cites the lead's protocol by path, commit and sha256 and never
  copies it.
- Q: Which no-send test log counts when the lead has several? → A: The log the lead names for the GO; until named, the
  newest log by modification time is recorded and GO stays open unless its summary reads "0 failed" with no FAIL line.
- Q: What counts as a "P5 value" in the grep receipt? → A: Any figure taken from a P5 row or total (USD charged,
  tokens, minutes, rc counts, song counts). The cap (5.00), the 0.01 hold and the protocol's own planning figures are not
  P5 values.
- Q: Does this feature give the GO? → A: No. It records a verdict per condition; the research lead writes the GO ruling
  in its own rulings record.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research checks the P5 package before GO (Priority: P1)

The research lead needs one record that states, with sources, whether each CR-24 condition holds for the committed P5
protocol, so the GO (or the hold) is traceable.

**Why this priority**: P5 may not send before the protocol sha is committed and the GO conditions hold.

**Independent Test**: A reader opens the check record and, for every CR-24 condition, finds a verdict (met, open,
blocked) with a file path, commit or sha256 that they can re-check themselves.

**Acceptance Scenarios**:

1. **Given** the committed P5 protocol, **When** the check is written, **Then** it records the protocol's commit and
   blob sha256 and states whether that commit precedes the first P5 send (or "first send not yet known").
2. **Given** the protocol's MG-1101 section, **When** the funding line is checked, **Then** the record quotes where the
   probe's money comes from (inside P5's 5.00) and what happens to it when the probe does not run.
3. **Given** the lead's no-send test, **When** the check is written, **Then** the record names the test script and the
   test log by path and sha256 and states pass or not pass from the log's own summary lines only.

### User Story 2 - The label "cost and process only, not evidence" is kept (Priority: P2)

The research lead needs proof that the protocol states P5 is cost and process only and that no P5 value appears in
RC1 or 400 USD study text.

**Why this priority**: P5 values must never become evidence or tune the study.

**Independent Test**: A reader repeats the grep receipt commands and gets the same counts.

**Acceptance Scenarios**:

1. **Given** the protocol label section, **When** checked, **Then** the record quotes its "not evidence" and
   "cost and process outcomes only" wording.
2. **Given** the RC1 and study text files named in the record, **When** the grep receipt runs, **Then** it lists every
   P5 mention and shows 0 cited P5 values (numbers from a P5 row or total).

### Edge Cases

- The no-send test log reports a failure, or several logs exist with different results: the record names each log,
  takes only the newest log's summary, and leaves GO open.
- The driver changes after the check: the record pins the driver sha256 it saw; a different sha at send time means the
  check no longer covers it.
- MG-1101 has no entry point in any built binary: the probe is "not run", and the funding line must say the 0.01 is held
  unspent.
- P5 has not ended when the receipt is taken: the grep receipt is a pre-receipt; the final receipt waits for P5's
  ENDED mark.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-000**: The check record MUST be the single file `docs/lab/research-review-audit/lanes/p5-check.md`.
- **FR-001**: The check record MUST give the P5 protocol's path, commit and blob sha256, and the order file's sha256.
- **FR-002**: The check record MUST state whether the protocol commit precedes the first P5 send, citing the lead's
  first-send time when reported; otherwise it says "first send not yet reported" and the item stays open.
- **FR-003**: The check record MUST quote the protocol's funding line for the MG-1101 probe (source: P5's 5.00 inside
  O's 305 cap on key 5; 0.01 held) and give a verdict.
- **FR-004**: The check record MUST name the driver and the no-send test script and log by path and sha256 and state
  pass or not pass from the log's summary lines only; the log counts as passing only if its summary reads "0 failed"
  and it holds no FAIL line, and it is the log the lead names for the GO (otherwise the newest log, GO open).
- **FR-005**: The check record MUST quote the protocol's "not evidence" and "cost and process only" wording.
- **FR-006**: The check record MUST include a grep receipt (exact commands, files, counts) showing 0 P5 values cited in
  RC1 text and in the 400 USD study text. A P5 value is any figure from a P5 row or total (USD charged, tokens,
  minutes, rc counts, song counts); the 5.00 cap, the 0.01 hold and the protocol's planning figures are not. The
  receipt is taken twice: a pre-receipt now and a final receipt after the lead reports P5's ENDED mark.
- **FR-007**: The check record MUST list the GO conditions with a verdict each and an overall GO verdict of
  "conditions met" or "open: <items>"; research's ruling itself is written by the research lead, not this feature.
- **FR-008**: Any change the lead must make (driver, test, protocol amendment) MUST go into a handoff note in the spec
  folder, never into lead-owned files.
- **FR-009**: The feature MUST stay outcome-blind: no P5, O or P2 run folder, cells file, index or run log result field
  is read, the rulings file of 2026-12-10 is not read, and no holdout path is opened, listed or searched (every find or
  grep prunes it).
- **FR-010**: The check record MUST list, from the protocol text only, the lane rules P5 must keep (key 5 only and no
  key switch on a spend refusal; a 429 never switches keys; one row at a time after O's ENDED mark; PAUSE checked at
  every row boundary; no row in the quiet window or after Sat 12-12 22:30 EST) with the protocol section for each.

### Key Entities

- **P5 protocol**: the lead's committed text (path, commit, sha256).
- **No-send test log**: the lead's test output (path, sha256, summary lines).
- **GO condition**: one row of the check with a verdict (met, open, blocked) and a source.
- **Grep receipt**: commands, file list, match counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of CR-24 conditions (protocol sha, funding line, no-send test, label, grep receipt) have a verdict
  and a re-checkable source in the record.
- **SC-002**: The grep receipt shows 0 P5 values cited in RC1 or study text.
- **SC-003**: 0 lead-owned files are edited and 0 run outputs are read by this feature (stated in the record).
- **SC-004**: Every condition not yet satisfiable (first send, passing test, P5 ENDED) is listed as blocked with what
  unblocks it.

## Assumptions

- The lead's protocol at main beedadd2d is the P5 protocol of record; research does not keep a second copy.
- "RC1 text" means `docs/lab/paper/manuscript.md` and `docs/lab/paper/technical-report.md`; "study text" means the 400
  USD study design files under `docs/lab/research-review-audit/agents-1210b/b105/`.
- Test logs and driver scripts live in the lead's folder outside the repository; reading a test log's summary lines is
  not reading run output.
- Times are EST.
