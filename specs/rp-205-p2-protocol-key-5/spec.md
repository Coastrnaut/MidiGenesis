# Feature Specification: P2 protocol check and key-5 release facts (RP-205, CR-25)

**Feature Directory**: `specs/rp-205-p2-protocol-key-5`
**Created**: 2026-12-10
**Status**: Draft
**Input**: Research ledger RP-205 (bound 2026-12-10 from alloc-research.md; owner 18:05 EST "Draft and bind tonight";
steer.md 844e3741f §2 lane rules and §10 "Lanes" row; closure register CR-25 at 93335f23b: "P2 protocol + GO; key-5
release facts", evidence "protocol; §84 four facts", predecessors "O, P5, P2 end"). Description block:
`docs/lab/research-review-audit/agents-1210b/b147-specify-inputs.md` (RP-205).

## Context

P2 is the O extension on key 5 (optimised stream, build v2 65bcd68d7): new-brief O / O-min pairs, exploratory, run
after P5. The lead wrote and committed the P2 protocol (`docs/lab/engineering/runs/p2-protocol.md`, main c58e70a8d,
deviation item 58). Since the alloc row was written the size and line changed by owner decisions the protocol quotes
(batch 03: 75 pairs; line 90.00 USD = 60.00 + batch 03).

Key 5 goes to the frozen ring only after O, P5 and P2 have all ended and been reconciled, and only after research
confirms four facts (steer.md 844e3741f §2; CLAUDE.md per-lane key rule of 2026-12-10 14:58 EST). The four facts are
listed in `docs/lab/research-review-audit/agents-1210b/b109-receipt1-refresh.md` §4 (row "Key-5 release to the frozen
ring"): (1) O ENDED and reconciled, P5 and P2 ended, no process on the optimised stream; (2) the key-5 `--fence-main`
lifted by one logged command with before/after lines; (3) both ledgers' key-5 totals side by side, no double count;
(4) a frozen no-send dry run shows key 5 selectable and the run lock free (never `fullsong --dry-run` or `--mock`).

This feature writes research's check of the P2 protocol and the key-5 release record template, and fills the record
only when the lead reports each fact. It does not run drivers, touch keys or ledgers, or read run output.

## Clarifications

### Session 2026-12-10

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Is P2 checked against the alloc row's size (about 50 pairs, cap 60) or the committed protocol's (75 pairs, line
  90.00)? → A: The committed protocol governs; each difference from the alloc row is listed with the owner words the
  protocol quotes, and research raises any words it cannot place in time.
- Q: Who writes "released" and in what order relative to the fence lift? → A: The lead lifts the key-5 fence by one
  logged command and reports the four facts; research fills the record and writes "released" only when 4 of 4 are
  sourced. No frozen-ring send on key 5 may precede the record time.
- Q: Where does the count of frozen key-5 sends before the record come from? → A: From the lead's report of the frozen
  ring's per-send key (process field), quoted with its source; research does not open the run log.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Research checks the P2 protocol against CR-25 (Priority: P1)

**Why this priority**: P2 may not send before its protocol sha is committed and research's checks hold.

**Independent Test**: For each CR-25 protocol item a reader finds a verdict with a path, commit or sha256 to re-check.

**Acceptance Scenarios**:

1. **Given** the committed P2 protocol, **When** the check is written, **Then** it records commit, blob sha256 and the
   order and brief-batch sha256s, and whether the commit precedes P2's first send (or "first send not yet reported").
2. **Given** the alloc row (~50 pairs, cap 60, exploratory), **When** compared with the protocol, **Then** every
   difference is listed with the owner words the protocol quotes for it.
3. **Given** the lead's no-send test log, **When** checked, **Then** it is named by path and sha256 with its summary line.

### User Story 2 - Research records the four key-5 release facts (Priority: P1)

**Why this priority**: no frozen-ring send on key 5 may happen before the record.

**Independent Test**: The record has four fact rows, each with the lead's source (commit, message time or log line
quoted by the lead) and a date after O, P5 and P2 reconcile.

**Acceptance Scenarios**:

1. **Given** O, P5 and P2 have ended and the lead reports their reconciliation lines, **When** research fills the
   record, **Then** each of the four facts has a source and a verdict, and the record date is after the last
   reconciliation.
2. **Given** the lead's process log list of frozen-ring sends, **When** checked, **Then** 0 key-5 frozen sends precede
   the record time.
3. **Given** any fact is missing, **Then** the record says "not released" and names the missing fact.

### Edge Cases

- P2 ends early ("not run (funds)" rows, spend refusal on key 5): P2 has still ended; the fact uses its ENDED line.
- A spend refusal on key 5 (P2's last key) stops P2; the refused cell is kept; the release still needs all four facts.
- The protocol quotes an owner time later than its own commit time: listed as a discrepancy for the lead.
- The lead reports facts in pieces over hours: each row carries its own time; the release time is the latest.
- A frozen-ring key-5 send is reported before the record: the record says "violation", names the send by the lead's
  reference, and the item goes to the lead and the owner; "released" is not written until the lead reconciles it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One research file MUST hold the P2 check and the release record:
  `docs/lab/research-review-audit/lanes/p2-check-key5-release.md`.
- **FR-002**: The P2 check MUST give the protocol's path, commit, blob sha256, order-file sha256 and batch sha256s as
  the protocol states them, with a match verdict against main.
- **FR-003**: The P2 check MUST compare the alloc row (about 50 pairs, cap 60, exploratory) with the protocol and list
  each difference with the owner words and time the protocol quotes, plus any time inconsistency; the committed
  protocol's values govern.
- **FR-004**: The P2 check MUST state whether the protocol commit precedes P2's first send, from the lead's report only,
  and quote the GO basis the protocol cites (standing GO once P5's ENDED mark is logged).
- **FR-005**: The P2 check MUST name the driver, the no-send test and its log by path and sha256 and quote only the
  summary line; passing means "0 failed" and no FAIL line.
- **FR-006**: The P2 check MUST list from the protocol text the lane rules (key 5 only, no key switch; 429 never a
  switch; one row at a time; first send only after P5's ENDED mark; PAUSE checked at row boundaries; no row in the quiet
  window or after Sat 12-12 22:30 EST; label "O-ext, added after O started", never pooled into O's primary, one
  labelled pooled sensitivity row).
- **FR-007**: The release record MUST have four fact rows (F1..F4, wording from b109 §4) each with source, time (EST)
  and verdict, a record time, and an overall "released / not released" line.
- **FR-008**: The release record MUST state the count of key-5 frozen-ring sends before the record time, taken from the
  lead's process log as the lead reports it; acceptance is 0.
- **FR-009**: The feature MUST stay outcome-blind: no run folder, index, cells file or run-log result field, no
  rulings-2026-12-10.md, no holdout path (every find or grep prunes it). No build, binary, token, ctest, send, key or
  ledger action.
- **FR-010**: Lead-owned changes MUST go to `specs/rp-205-p2-protocol-key-5/handoff.md`.

### Key Entities

- **P2 protocol ref**: path, commit, sha256s.
- **Difference row**: alloc value, protocol value, owner words and time quoted, discrepancy note.
- **Reconciled**: a lane is reconciled when the lead has logged its ENDED mark and its reconciliation line (S0, final
  S, the lane's spend against its line) and reported both to research.
- **Release fact**: id F1..F4, text, source, time, verdict.
- **Release record**: four facts, record time, frozen key-5 sends before it, overall line.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of CR-25 protocol items have a verdict and a re-checkable source.
- **SC-002**: The release record has 4 of 4 facts sourced before it says "released"; otherwise "not released".
- **SC-003**: 0 key-5 frozen-ring sends before the record time.
- **SC-004**: 0 lead-owned files edited and 0 run outputs read.

## Assumptions

- The lead's protocol at main c58e70a8d is P2's protocol of record; research keeps no copy.
- The four facts are those of b109 §4 (which summarised the §84/§86/§87 rulings as process facts); this feature does not
  reopen the rulings file.
- RP-204 (P5 check) precedes this feature; P5's ENDED mark feeds both.
- Times EST.
