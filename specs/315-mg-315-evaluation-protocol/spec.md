# Feature Specification: MG-315 Evaluation protocol

**Feature Branch**: `315-mg-315-evaluation-protocol`

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-315 Evaluation protocol: Plan owner walkthroughs and optional consenting human tests, accessibility (Narrator, keyboard, contrast) and instrumentation (local only, no telemetry). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: No mandatory participant study or invented human evidence; owner-only decisions documented. Deliverables: docs/round3/evaluation/protocol.md with walkthrough scripts, record forms, what counts as evidence vs automation, plus a checker registered in CTest that rejects any protocol/report text presenting automation or the owner walkthrough as participant research. Research/design-only: no product code changes. Sources S410-S413."

## Clarifications

### Session 2026-11-30

Resolved autonomously with documented, reversible defaults (owner directive: work autonomously).

- Q: Where are filled walkthrough records stored and scanned? → A: One Markdown file per record under `docs/round3/evaluation/records/` (`W<n>-<date>.md`); the protocol ships only blank forms; the checker scans the protocol and every file in `records/`.
- Q: How can the protocol list forbidden wording without tripping its own checker? → A: Text inside the single `## Forbidden wording` section is exempt; everywhere else the phrases are rejected.
- Q: What instrumentation does this feature add? → A: None in the product; it defines an opt-in manual/local procedure (stopwatch or a local log file the owner keeps in the records folder); any in-app instrumentation is a later feature and must stay local-only.
- Q: Which accessibility results does MG-315 produce? → A: None; it defines checks, thresholds and evidence classes; results come from MG-308/MG-540/MG-568 and stay `pending` here.
- Q: What identifying data may records contain? → A: Performer role only (`owner` or a pseudonym such as `P1`); no names, e-mail addresses, user-profile paths or recordings of people.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Owner runs a scripted walkthrough and records it honestly (Priority: P1)

The project owner (the only required human evaluator) opens the evaluation protocol, picks a walkthrough
script (for example "first song", "edit a track", "reject a proposal", "close and resume"), performs it in the
native application on their own machine, and fills a record form. The form captures only what the owner
actually did and observed, the build/revision used, and states plainly that it is an owner walkthrough, not
participant research.

**Why this priority**: The owner decision (no participant study) makes owner walkthroughs the only human
evaluation that Round 3 relies on; downstream features (MG-540, MG-568, MG-569) reference this protocol.

**Independent Test**: Read the protocol; every walkthrough script has an ID, preconditions, numbered steps,
observable success criteria and a linked record form; the checker passes on the committed protocol.

**Acceptance Scenarios**:

1. **Given** the protocol, **When** the owner selects walkthrough W1, **Then** the script lists preconditions,
   steps, expected observable outcome and the record form fields to fill.
2. **Given** a blank record form, **When** no walkthrough was performed, **Then** the status field is
   `pending` and no observation fields carry results.
3. **Given** a filled record, **When** it is summarised in a report, **Then** it is labelled "owner
   walkthrough (n=1, project owner)" and never as a participant study or user research.

---

### User Story 2 - Optional consenting human test (Priority: P2)

If the owner later chooses to invite another person, the protocol gives an optional, consent-first session
plan (thinking-aloud style, S413) with a consent record, the right to stop at any time, no personal data
beyond a pseudonym, and local-only storage. Nothing in Round 3 depends on it happening.

**Why this priority**: Allowed but explicitly optional; it must not become a hidden requirement.

**Independent Test**: The optional section exists, is marked optional, requires a consent record before any
observation, and every feature acceptance in the protocol is satisfiable without it.

**Acceptance Scenarios**:

1. **Given** no consenting participant, **When** a feature gate is evaluated, **Then** no gate is blocked
   and the optional test status is `not performed`.
2. **Given** a participant who has not signed the consent record, **When** a session is proposed, **Then**
   the protocol says the session must not start.

---

### User Story 3 - Accessibility checks with clear evidence class (Priority: P2)

The owner (or an automated test) checks keyboard-only operation, Narrator announcements and contrast. The
protocol separates automated checks (contrast computation, focus-order tests) from manual Narrator
observations, cites WCAG 2.2 and Narrator documentation (S410, S411) and records results only if observed.

**Independent Test**: Accessibility section lists each check with its evidence class (automated / owner
manual), the WCAG success criterion or Narrator command it relates to, and a result field defaulting to
`pending`.

**Acceptance Scenarios**:

1. **Given** a contrast pair, **When** checked, **Then** the threshold (4.5:1 text, 3:1 large text and
   non-text) and the computation method are stated, and the result is automation evidence.
2. **Given** a Narrator check not performed, **Then** the result is `pending`, never assumed.

---

### User Story 4 - Local-only instrumentation (Priority: P3)

Walkthrough timing and click counts may be captured locally (manual stopwatch or a local log the owner
starts), stored under the project's evaluation folder, never transmitted. No telemetry exists or is added.

**Independent Test**: The instrumentation section states local storage location, opt-in start, deletion,
and "no network"; the checker rejects text claiming telemetry upload.

---

### User Story 5 - Checker blocks evidence inflation (Priority: P1)

A maintainer runs the CTest checker; it fails if the protocol or any evaluation report presents automation,
scripted journeys or the owner walkthrough as participant research, user research, a user study, or claims
counts of participants that were not recorded.

**Independent Test**: Negative self-test feeds mutated copies (forbidden phrases, missing marker, missing
sections, filled result without performer/date, consent-less participant record) and expects each to be
detected.

### Edge Cases

- A report quotes a forbidden phrase in order to forbid it: allowed only inside an explicit "Forbidden
  wording" list or a quoted negative statement marked as such.
- A record says `performed` but lacks date, revision or performer role: rejected.
- Owner chooses to skip Narrator because it is unavailable: status `not performed (reason)`, not `pass`.
- Automation results pasted into an owner record: the evidence class must be `automated`, not `owner`.
- Participant count > 0 without a consent record ID: rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The protocol MUST state that no participant study is required (owner decision) and that no
  Round 3 gate depends on human participants.
- **FR-002**: The protocol MUST define at least 6 owner walkthrough scripts (IDs W1..), each with
  preconditions, numbered steps, observable success criteria, related Round 3 features and a record form.
- **FR-003**: The protocol MUST define a record form with fields: walkthrough ID, status
  (`pending`/`performed`/`not performed`), performer role, date, source revision, build type, evidence class,
  observations, issues, and owner decisions.
- **FR-004**: The protocol MUST define evidence classes (automated test, scripted measurement, owner
  walkthrough, optional consenting participant session) and state what each can and cannot support.
- **FR-005**: The protocol MUST include an optional consenting human-test plan: consent record, withdrawal,
  pseudonymous IDs, local-only data, no compensation or recording without consent, and explicit "optional".
- **FR-006**: The protocol MUST include accessibility checks for keyboard-only operation, focus visibility,
  Narrator naming/announcements and contrast with cited thresholds (S410, S411) and evidence class per check.
- **FR-007**: The protocol MUST define local-only instrumentation (opt-in, local storage, deletion, no
  network, no telemetry).
- **FR-008**: The protocol MUST record owner-only decisions (decision, date/source, scope) in a table.
- **FR-009**: A checker MUST validate the protocol structure (required sections, walkthrough fields, record
  form fields, evidence classes, source IDs S410..S413 present in the register) and reject participant-
  research wording about automation or owner walkthroughs.
- **FR-010**: The checker MUST also scan evaluation reports under `docs/round3/evaluation/` and reject a
  performed record lacking date, revision or performer role, and any participant session lacking a consent ID.
- **FR-011**: The checker MUST have a negative self-test registered in CTest under the `governance.` prefix.
- **FR-012**: The protocol MUST NOT contain any filled results; all result fields ship as `pending`.
- **FR-013**: Forbidden participant-research wording MAY appear only inside the protocol's `## Forbidden wording`
  section; records under `docs/round3/evaluation/records/` have no exemption.
- **FR-014**: Records MUST identify the performer by role or pseudonym only; the checker rejects e-mail
  addresses and user-profile paths in records.
- **FR-015**: Existing governance and docs checks and all prior evidence MUST remain unchanged and passing;
  the feature only adds files and the two new CTest entries (plus the shared Round 3 informs allowance in the
  research register check).

### Key Entities

- **Walkthrough script**: ID, title, journey, preconditions, steps, success criteria, features.
- **Record form**: one per performed or pending walkthrough; status and evidence class.
- **Evidence class**: automated, scripted-measurement, owner-walkthrough, participant-session (optional).
- **Owner decision**: ID, decision, source/date, effect.
- **Consent record** (optional): pseudonymous ID, date, scope, withdrawal note.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of walkthrough scripts have all required fields (checker reports 0 defects).
- **SC-002**: Negative self-test detects 100% of seeded defects (at least 8 defect kinds).
- **SC-003**: Zero filled results in the committed protocol; all record statuses `pending`.
- **SC-004**: All four source IDs S410..S413 resolve in the research register with full fields.
- **SC-005**: Every accessibility check states its evidence class and threshold/command.

## Assumptions

- The owner is the only evaluator; "owner walkthrough" means n=1 by the project owner (memory decision:
  no participant study; MG-119/070..075 human gates not_applicable).
- MG-314 (usability baseline) may not be merged yet; the protocol references it by ID only.
- The checker is Python stdlib, offline, registered in tests/CMakeLists.txt.
- No product code changes; downstream features (MG-540, MG-568, MG-569) consume the protocol.
