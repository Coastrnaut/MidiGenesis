# Feature Specification: Automatic intended-versus-actual coverage receipts (MG-3647)

**Feature Branch**: `feat/mg-3647-coverage`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3647: automatic intended-versus-actual coverage receipts for Morph and experiment runs. Every
request records requested, applicable, changed, scored and accepted counts by actual lane, section and field; whether the
scored lead was changed, with its changed event ids; no-op, refused, empty-scope and unsupported outcomes separately; a
coverage receipt of expected playable lanes against tested lanes (single-lane arm INCOMPLETE until every eligible lane is
accounted for, all-part arm lists its changed lanes); LEAD-NOT-TESTED in the summary when the scored lead never changed;
fixtures for lead changed, lead untouched, empty scope, no-op and refused." Source: Codex steer 2a6dbd689 (3 of the 4
measured leads, 134 SYNPAD, 163 EP and 051 SOLO, were never pitch-tested, and nothing flagged it).

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: Does an INCOMPLETE receipt or LEAD-NOT-TESTED change a run's exit status, ranking or acceptance? → A: No. The receipt
  is evidence only; exit codes, scores, rankings and verdicts are unchanged (FR-011).
- Q: Does a change to the lead lane in any section count as a lead test, or only in the lead's scored section? → A: Any
  section of the lead lane counts; the record lists the sections, so a reader can see which.
- Q: Where does the Morph tool put its receipt, given that it prints its result rather than writing a run folder? → A: In
  its JSON result under `coverage.receipt`, and also in a file when `--coverage-out PATH` is given; the experiment runner
  always writes `coverage.json` in its workspace.
- Q: How many expected-lane reads may a run make? → A: One chart extract per track that has notes in the parent, per
  touched section; when a read fails the lane is listed as `unknown` with the error and the receipt reads INCOMPLETE.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See at once that the scored lead was never changed (Priority: P1)

A music operator runs a Morph comparison or an experiment on a parent song whose scored lead is, say, SYNPAD, but the
edit scope is another lane. Today the run reports scores and nothing says the lead was untouched. With this feature the
run's summary line says LEAD-NOT-TESTED and names the lead, and the coverage receipt shows the lead lane as not tested.

**Why this priority**: This is the failure that happened (Codex steer 2a6dbd689). It decides whether a comparison measures
what the operator believes it measures.

**Independent Test**: Run the coverage tests on the dev fixture with a request that edits BASS while the scored lead is
CLAV: the summary contains LEAD-NOT-TESTED CLAV and `lead_changed` is false; then a request that edits CLAV notes: the
summary has no LEAD-NOT-TESTED, `lead_changed` is true and the changed CLAV event ids are listed.

**Acceptance Scenarios**:

1. **Given** a run whose scored requests changed no event of the lead lane, **When** the run finishes, **Then** its
   summary line contains `LEAD-NOT-TESTED <lead>` and the receipt has `lead_tested: false`.
2. **Given** a run where at least one scored request changed lead events, **When** the run finishes, **Then** the
   request record has `lead_changed: true`, the changed lead event ids, and the summary does not contain LEAD-NOT-TESTED.

---

### User Story 2 - Count intended against actual for every request (Priority: P1)

For every Morph setting and every experiment choice the operator sees, by actual lane, section and field (pitch, onset,
duration, velocity, added, removed), how many events were requested, applicable, changed, scored and accepted.

**Why this priority**: Without per-field counts a request that asked for pitch but changed only velocity, or changed
nothing, looks the same as a real pitch test.

**Independent Test**: Feed recorded review rows (fixtures) to the record builder and compare the counts with the known
changes.

**Acceptance Scenarios**:

1. **Given** a request asking for pitch changes on 3 BASS events in section 2 that changed 2 of them and was scored and
   eligible, **When** the record is built, **Then** the BASS/2/pitch row reads requested 3, applicable 3, changed 2,
   scored 2, accepted 2.
2. **Given** a request that was scored but not accepted, **When** the record is built, **Then** its accepted counts are 0
   and its changed and scored counts are kept.

---

### User Story 3 - Untested outcomes are never counted as tests (Priority: P1)

No-op, refused, empty-scope and unsupported outcomes (and failed or pending requests) are listed separately with their
reasons. They never add to the tested lanes, the changed counts or the lead test.

**Independent Test**: Fixtures for a no-op (scored, nothing changed), a refused request, an empty scope and an
unsupported strategy each produce their own outcome with a reason and leave `tested_lanes` empty.

**Acceptance Scenarios**:

1. **Given** a request that ran but changed no event, **When** recorded, **Then** its outcome is `no-op` with a reason and
   it is not tested.
2. **Given** a refused request, an empty section, or a strategy with no supported adapter, **When** recorded, **Then** the
   outcome is `refused`, `empty-scope` or `unsupported`, with the refusal text as the reason.

---

### User Story 4 - A coverage receipt per run and per arm (Priority: P2)

Each run writes a coverage receipt that lists the expected playable lanes of the parent (in the sections the run
touched) against the lanes actually tested. A single-lane arm reads INCOMPLETE until every eligible lane is accounted for
(tested, or listed with an untested outcome and reason). An all-part arm lists its actual changed lanes. Receipts of
several single-lane runs on the same parent can be merged into one arm receipt.

**Independent Test**: Build a receipt from fixture records and an expected-lane list with two eligible lanes where only
one has a record: the status is INCOMPLETE and the other lane is listed as missing; add a record for it and merge: the
status is COMPLETE.

**Acceptance Scenarios**:

1. **Given** a single-lane run that tested one of nine eligible lanes, **When** the receipt is written, **Then** it reads
   INCOMPLETE and lists the eight missing lanes.
2. **Given** an experiment whose choices each change several lanes, **When** the receipt is written, **Then** the arm is
   `all-part` and the receipt lists the lanes actually changed by scored requests.
3. **Given** single-lane receipts for every eligible lane of one parent, **When** they are merged, **Then** the merged
   receipt reads COMPLETE; receipts of different parents or leads are refused.

### Edge Cases

- A lane that has notes in the song but none in the touched sections is not expected for that run; it is listed under
  `other_lanes` by track name.
- A lane whose notes are all locked is playable but not eligible; it never makes a single-lane arm incomplete.
- A request that adds or removes notes counts them under `added` and `removed`; added notes have no parent event id, so
  only their count is recorded for the lead.
- A whole-lane replace request has no per-field request; its requested count is recorded under the field `replace`.
- Duplicate requests (experiment aliases) are recorded once, under the request that ran.
- An experiment choice skipped by its round condition or a fixed timing ceiling is listed as `no-op` with the reason
  prefixed `skipped: `.
- A run that stops early (budget, cancel) still writes a receipt; pending requests are listed as `pending` and the arm is
  INCOMPLETE.
- If the expected lanes cannot be read (export or extract fails), the lane is listed as `unknown` with the error and the
  receipt reads INCOMPLETE.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every Morph setting and every experiment choice MUST produce one request record with requested,
  applicable, changed, scored and accepted counts per actual lane, section and field, where field is one of pitch, onset,
  duration, velocity, added, removed (and `replace` for whole-lane replace requests and `other` for policy or selector
  settings whose fields are known only after applying, requested count only). Changed counts come from what the applied
  edit actually did to the parent; scored counts are the changed counts of a request that received scores; accepted
  counts are the changed counts of a request that the tool itself marks eligible after all its own guards (in the
  experiment runner, including the acceptance verdict where acceptance ran). (AC-1)
- **FR-002**: Each request record MUST state `lead_changed` (true only when an event of the scored lead lane was changed,
  added or removed in a request that was scored) and list the changed lead event ids. (AC-2)
- **FR-003**: Each request record MUST carry one outcome: `tested`, `no-op`, `refused`, `empty-scope`, `unsupported`,
  `failed` or `pending`, with a reason for every outcome other than `tested`. Only `tested` records count towards changed,
  scored and accepted totals, tested lanes and the lead test. (AC-3)
- **FR-004**: Morph strategies skipped before scoring (disabled, field locked, no change in selection, no supported
  adapter) MUST be listed as untested outcomes with the skip reason. (AC-3)
- **FR-005**: Each run MUST write a coverage receipt (`mg.coverage.receipt/1`) with the parent chart hash, the scored lead,
  the expected playable lanes of the parent in the touched sections (with eligible flags), the tested lanes, the changed
  lanes, every untested outcome, the per-lane accounting (tested, untested with reason, or missing) and a status. The
  experiment runner writes it as `coverage.json` in its workspace; the Morph tool includes it in its JSON output under
  `coverage.receipt` and also writes it to the file named by `--coverage-out`. (AC-4)
- **FR-006**: The arm kind MUST be `single-lane` when every request names one lane and `all-part` otherwise. A
  single-lane arm MUST read INCOMPLETE while any eligible expected lane is missing or any request is pending or failed; an
  all-part arm MUST list its changed lanes and read INCOMPLETE while any request is pending or failed. (AC-4)
- **FR-007**: A merge command MUST combine receipts of the same parent chart hash and lead into one arm receipt and
  re-derive its status; it MUST refuse receipts of different parents or leads. (AC-4)
- **FR-008**: The run summary line MUST contain `LEAD-NOT-TESTED <lead>` when no tested request changed the scored lead.
  The Morph and experiment JSON results carry the summary line in `coverage.summary`, and both tools also print it on
  standard error. (AC-5)
- **FR-009**: Fixtures and an automated test MUST cover lead changed, lead untouched, empty scope, no-op and refused, and
  the test MUST be registered in CTest. (AC-6)
- **FR-010**: Receipt hashing and canonical JSON MUST use the existing review evidence helpers (the shared evidence
  server); the feature adds no new hashing code.
- **FR-011**: The feature MUST NOT change scores, rankings, eligibility, acceptance verdicts or the existing result fields
  of either tool; it only adds the coverage records, the receipt and the summary.
- **FR-012**: Receipts MUST hold only counts, lane codes, track names, section numbers, event ids, hashes and reasons; no
  chart text or note data. Lanes, ids and records MUST be in a stable sorted order so the same run gives the same receipt
  hash.

### Key Entities

- **Request record**: one per Morph setting or experiment choice: id, lanes and sections requested, the count rows (lane,
  section, field, requested, applicable, changed, scored, accepted), outcome, reason, `lead_changed`, lead event ids and
  added lead note count.
- **Coverage receipt**: per run or merged arm: parent hash, lead, arm kind, expected lanes, tested and changed lanes,
  per-lane accounting, untested outcomes, totals, status (COMPLETE or INCOMPLETE), `lead_tested` and the summary line.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of fixture runs whose lead was not changed, the summary line contains LEAD-NOT-TESTED; in 0% of
  fixture runs whose lead was changed.
- **SC-002**: Each of the five fixture cases (lead changed, lead untouched, empty scope, no-op, refused) yields the
  expected outcome and counts, checked by one automated test.
- **SC-003**: A single-lane run on a parent with more than one eligible lane reads INCOMPLETE, and a merged set covering
  every eligible lane reads COMPLETE, in the automated test.
- **SC-004**: Existing Morph and experiment results keep every existing field value unchanged for the same inputs (only
  the `coverage` field is added, plus `actual_changes` on each scored experiment decision row).

## Assumptions

- Lanes are the dialect lane codes the review evidence reports (for example BASS, CLAV, STRINGS); the scored lead is the
  run's `lead` code.
- Expected playable lanes come from the parent chart: every exported track with notes, extracted in each touched section;
  a lane is eligible in a section when it has editable (unlocked) notes there.
- "Accounted for" means tested, or recorded with an untested outcome and reason; a lane with no record is missing.
- Applicable counts equal the requested counts of requests that reached scoring (for Morph, the unlocked selected events of
  the setting); requests refused before scoring have zero applicable events.
- The receipt is evidence for operators and reviewers only; it does not gate acceptance (a later feature may).
- Tests use the dev fixtures and the prototype binaries; no private songs are committed.
