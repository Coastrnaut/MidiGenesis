# Feature Specification: Proof D acceptance (24 captured cases, 4 live sends)

**Feature Branch**: `feat/proof-d-specs` (implementation: `feat/mg-3588-3592-proof-d`)

**Created**: 2026-12-14

**Status**: Draft

**Input**: Proof D, part 5. Codex steer 03fe6f938, proof table row D: "24 captured-response UI cases, six per verb,
including refusal, ambiguity, cancellation and stale state. Require 24 expected outcomes. Add one live sentence per verb.
Verify exact transmitted text and actual workspace delta." Cap paragraph: "Cap live work at 24 subscription calls, no
retries or API fallback. Stop on scope leak, unknown auth/usage, 79% weekly or any stricter guard. Pause at 95% five-hour
usage or earlier configured limit." Codex d40c4f92a section 5: "D · Studio controls ... Captured cases first"; "24 sends
maximum: A 0, D 4, B 6, E 4, C 10. Count every attempt." PM accept f5e409a19.

## What the code does today

Nothing: MG-3588..3591 add the route, verbs, candidate store wiring and lane wiring. Proof A (MG-3570..3574) passed
400/400 with zero calls; its workspace items owed to D (Codex 01:13: "Carry missing Studio wiring into D explicitly") are
the studio round trip of a chart project.

## Clarifications

### Session 2026-12-14

Answered with the recommended option (autonomous run; reversible lead defaults).

- Q: How is each captured case stored? → A: One folder per case under tests/fixtures/proof_d/cases/<case-id>/ with case.json (verb, fixture, selection, sentence, expected outcome, expected delta), reply.txt (the stored reply the fake claude returns) and expected_request.txt (the exact expected transmitted bytes); the fake claude refuses a request whose case id does not match.
- Q: Do the two proof A round-trip cases count among the 24? → A: No. They are two extra cases (ids ra-035 and ra-002) reported on their own lines after the 24, so the proof D count stays 24 of 24 and the round trip 2 of 2.
- Q: What does "stale base" mean for Create and Ask? → A: Create: another candidate is applied to the open project while the Create preview is open, so Apply refuses `candidate.stale`. Ask: the song changes while the answer is shown, so the answer is marked "based on an older version" and nothing is written.
- Q: Who makes the four live sends, and how? → A: The person (the owner, or someone the owner names) in the studio GUI, through the same verb layer and preview the cases use; the lead only prepares the project and sentences and builds the record. No agent session drives a live send.
- Codex ruling 9ede3ea1b (relayed by the lead, 2026-12-14): (1) self-reported usage readings are acceptable; both values are shown with source and age, valid at most 10 minutes, invalid after any send, checked again at launch; missing readings block the send. (2) The proof budget is one durable 24-send budget across projects and restarts, split D 4, B 6, E 4, C 10 (MG-3588 FR-018); captured cases cost zero; a started send counts even if cancelled; no reset replenishes it. (3) The 95% five-hour pause (configurable lower) and the 79% weekly stop are accepted by Codex; the 95% default is confirmed by the owner (owner decision 91, relayed by the PM: "yes approve all as recommended"). (5) Sends are made by the owner or an explicitly named person in the studio, after the captured checks, with the same preview and consent; the lead prepares and records. Confirmed by the owner (owner decision 91, relayed by the PM: "yes approve all as recommended"): the owner makes the live sends in Studio, or a person the owner names later, after the captured checks and with the same preview and consent; the lead prepares and records. (6) Codex's genre cause check stays outside D: no D task covers it; it uses the existing offline route first, and a separate research item covers only missing brief-to-engine controls.
- Q: Where does the live evidence go? → A: A run folder out/proof-d/<run-id>/ (gitignored) holding call records, previews, replies and deltas; the summary and file hashes are committed to docs/lab/engineering/reports/proof-d-record.md by a `studio proof-d record` command that reads the project's provider audit; never transcripts, credentials, key or request-log files.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 24 captured cases pass offline (Priority: P1)

A maintainer runs the proof D suite. It drives the studio's four verbs through the fake claude program with 24 stored
replies (six per verb) and checks, for each case, the exact transmitted text, the outcome and the workspace delta. No
real call is made.

**Why this priority**: Codex requires the captured cases before any live send; they are the proof's repeatable part.

**Independent Test**: The suite alone, with the fake claude; count program starts of the real CLI (must be 0).

**Acceptance Scenarios**:

1. **Given** the 24 cases, **When** the suite runs, **Then** each case reports its expected outcome, and 24 of 24 match.
2. **Given** each verb, **When** its six cases are listed, **Then** they include at least: one success, one refusal (scope,
   lock, no-op or decline), one ambiguity question, one cancellation and one stale base (Ask: a stale base is shown as a
   refreshed context, not a write).
3. **Given** any case, **When** it runs, **Then** the transmitted text equals the case's expected bytes, and the workspace
   delta (versions added, score hash before and after, candidates added) equals the case's expected delta.
4. **Given** any case that ends in refusal, cancellation or ambiguity, **Then** the delta is empty (no version, score
   hash unchanged).

---

### User Story 2 - Four live sends, one per verb (Priority: P1)

After the captured cases pass and the PM GO is recorded, the owner (or a person the owner names later; owner decision 91) sends one live
sentence per verb through the studio GUI on the subscription; no agent session drives a send. Each send is previewed, counted, guarded and recorded; the transmitted text and the workspace delta
are checked against the case expectations for shape.

**Why this priority**: It is the only evidence that the real route works end to end.

**Independent Test**: The live protocol on one fixture project, stopped at the first stop rule.

**Acceptance Scenarios**:

1. **Given** captured cases 24/24 and a PM GO, **When** the four live sends run, **Then** each is counted against D's share
   (4) of the durable proof budget and the record shows the attempt number, the CLI version, the flags, the auth mode and
   both usage readings with their source and age.
2. **Given** a live send, **When** it ends, **Then** the record holds the transmitted text hash (equal to the text shown
   in the preview), the reply hash, the outcome and the workspace delta.
3. **Given** a stop rule (scope leak, unknown auth or usage, weekly at or above 79%, a stricter guard), **When** it
   fires, **Then** the protocol stops, the remaining sends are not made, and the record says which rule fired.
4. **Given** five-hour usage at or above 95% (the default, confirmed in owner decision 91; or the earlier configured limit), **When** a send is due, **Then** the
   protocol pauses and resumes only after a new reading below the limit.
5. **Given** a failed or cancelled live send that had started, **Then** it is not retried, no API or other provider is
   used, and it still counts against D's share.
6. **Given** missing readings, readings older than 10 minutes or readings taken before the previous send, **When** a send
   is due or about to launch, **Then** it is blocked until new readings are entered.

---

### User Story 3 - Proof A's owed studio round trip (Priority: P2)

For industrial 035 and funk 002: open the effective source as a studio project, reopen and re-export, make one
occurrence-local edit through the Section edit verb (captured reply), check siblings and boundary state, save, reopen,
undo, and compare the restored base hash.

**Why this priority**: Codex 01:13 left these owed for proof A's broader acceptance and moved the studio wiring into D.

**Independent Test**: Two captured cases (one per genre), zero calls.

**Acceptance Scenarios**:

1. **Given** each source, **When** opened, reopened and re-exported, **Then** the canonical hash equals the delivered
   MIDI's.
2. **Given** the occurrence-local edit, **Then** sibling occurrences and boundary state are unchanged, and after undo the
   score hash equals the base hash.

### Edge Cases

- The fake claude reply is the wrong case (case id mismatch): the case fails, never passes by accident.
- A live send that gets a 429 or a spend refusal: recorded, counted, not retried; the protocol stops.
- Live sends span two days or a studio restart: the proof budget carries across projects and restarts and cannot be
  reset or replenished; readings never carry across (a new reading is needed before each send).
- Codex's zero-call genre cause check is not part of D (ruling 9ede3ea1b item 6).
- The suite runs in the core-only presets: the GUI cases are skipped there and run in the Release suite (offscreen).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The suite MUST hold 24 named captured cases, six per verb, each with: sentence, project fixture, selection,
  stored reply, expected transmitted text (bytes), expected outcome and expected workspace delta.
- **FR-002**: Each verb's six cases MUST include at least one success, one refusal, one ambiguity, one cancellation and one
  stale-base case.
- **FR-003**: The suite MUST make zero real calls: it runs only with the fake claude program and fails if the real
  program is started.
- **FR-004**: The suite MUST report 24 lines, one per case, with case id, verb, expected and actual outcome, and pass
  only when 24 of 24 match; the two round-trip lines of FR-009 follow and are counted separately (2 of 2).
- **FR-005**: The live protocol MUST make at most four sends, one per verb, only after FR-004 passes and a PM GO is
  recorded; every started attempt counts, including cancelled ones; no retry, no API or other provider fallback; sends
  draw only on D's share (4) of the durable 24-send proof budget (MG-3588 FR-018: D 4, B 6, E 4, C 10, across projects
  and restarts, never reset); captured cases cost zero.
- **FR-006**: The live protocol MUST stop on scope leak, unknown auth or usage, weekly usage at or above 79% or a stricter
  configured guard, and MUST pause at five-hour usage at or above 95% (the default, configurable or set lower; owner decision 91) or an earlier configured limit;
  readings are shown with source and age, valid at most 10 minutes, invalid after any send and checked again at launch;
  missing readings block the send.
- **FR-007**: Each live send MUST be recorded with the MG-3588 call record plus the verb, the preview text hash, the
  outcome, the workspace delta and the proof budget state (D's sends of 4 and the budget's total of 24).
- **FR-008**: The evidence record MUST be written as a run folder outside the repository (transcripts and replies stay
  there) with only hashes and the summary committed; no credentials, no key or request-log files.
- **FR-009**: The two proof A round-trip cases (industrial 035, funk 002; ids ra-035, ra-002) MUST be part of the suite as
  two extra captured cases with zero calls, reported after the 24 and not counted in them.
- **FR-010**: Each captured case MUST live in tests/fixtures/proof_d/cases/<case-id>/ as case.json, reply.txt and
  expected_request.txt; the fake claude MUST refuse a request whose case id does not match.
- **FR-011**: Stale base MUST mean: Create, Section edit, Global change: the open song changed after the preview, so Apply
  refuses `candidate.stale`; Ask: the answer is marked as based on an older version and nothing is written.
- **FR-012**: Live sends MUST be made by the owner in Studio, or a person the owner names later, after the captured
  checks and with the same preview and consent (owner decision 91, relayed by the PM: "yes approve all as recommended"); the lead only prepares and records. The live record
  MUST be built by `studio proof-d record` from the project's provider audit into out/proof-d/<run-id>/ with the summary
  and hashes at docs/lab/engineering/reports/proof-d-record.md.

### Key Entities

- **Captured case**: id, verb, fixture, selection, sentence, stored reply, expected text, expected outcome, expected delta.
- **Case result**: id, actual text hash, actual outcome, actual delta, pass/fail.
- **Live send record**: call record, verb, preview hash, outcome, delta, D count, proof total, stop rule if fired.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 24 of 24 captured cases match their expected outcomes, with 0 real calls.
- **SC-002**: At most 4 live sends, 0 retries, 0 fallback calls.
- **SC-003**: For each live send, the transmitted text hash equals the preview hash (4 of 4 or every send made before a stop).
- **SC-004**: 0 workspace changes outside the bound scope in any case or send.
- **SC-005**: The two proof A round-trip cases restore the base hash after undo (2 of 2).

## Assumptions

- The live sends happen only after the pinned gate is green and the PM GO is given; this feature specifies the protocol
  and the record, it does not authorize spending.
- The fixture projects come from the proof A corpus sources (industrial 035, funk 002) and small synthetic songs; no
  holdout material.
- The live sentences are written by the PM or owner before the run and recorded verbatim.
