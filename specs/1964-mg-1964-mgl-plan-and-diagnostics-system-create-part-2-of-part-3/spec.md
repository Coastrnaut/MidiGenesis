# Feature Specification: Full typed diagnostics in plan repair turns (MG-1964)

**Feature Branch**: `feat/g012-mgl`

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "Plan repair turn payload: full typed diagnostics in repair turns. When the song-session planner refuses a model's first plan reply and sends its one repair turn, the repair request (kit prompt versions 2 and 3) must carry the full diagnostic message of every failed check, its hint, the rejected plan text as the model wrote it (bounded), and the minimal conflict set with hard or soft labels. The historical MG-593 v1 repair wording stays byte for byte. A new prompt catalogue version (plan.repair v3) holds the wording; earlier pins never change." AC-3: A plan repair turn sends the full diagnostic message, the hint, the rejected plan and the minimal conflict set with hard or soft labels. Test `ai.repair_turn_payload` [fail: the repair turn sends only the code]. Source CAP-0409 (part 3), actor system, artifact MGL plan and diagnostics.

## Clarifications

### Session 2026-12-19

- Q: In which order do the parts of the repair turn appear? → A: Failed checks (code, location, message, required), then the conflict set (hard lines, then soft lines), then the rejected plan in a fenced block, then the lint report, then the closing instruction (lead default, autonomous run).
- Q: Do the stored plan events or the repair report change shape? → A: No; only the request text (and so its recorded digest) changes; event fields, the MG-1982 repair report and the attempt history are unchanged.
- Q: Does a person's local repair of a refused plan (no provider) use the new payload? → A: No; it sends nothing, so it is out of scope.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The model sees everything it needs to fix its plan (Priority: P1)

A person asks the connected model for a song plan. The model's first reply fails the plan checks (for example an MGL error and an unenforced kit advisory). The product sends one repair turn. Today the turn names each failed check with its location, message and hint plus the lint report, but not the plan the model wrote, and it does not say which problems block acceptance and which are only advice. After this feature the repair turn also quotes the rejected plan and lists the minimal conflict set: each distinct problem once, labelled `hard` (must be fixed for the plan to be accepted) or `soft` (advice that does not block acceptance).

**Why this priority**: It is the whole capability; a model that sees only codes repairs blindly.

**Independent Test**: A scripted mock provider returns an invalid first plan; the test reads the second recorded request and checks that it carries the message, the hint, the rejected plan text and the labelled conflict set (`ai.repair_turn_payload`).

**Acceptance Scenarios**:

1. **Given** a first reply whose plan fails one check with message M and hint H, **When** the planner sends its repair turn, **Then** the repair text contains M, H, the rejected plan text as the model wrote it, and a conflict-set line for that check labelled `hard`.
2. **Given** a first reply that also triggers an unenforced advisory, **When** the repair turn is built, **Then** the advisory appears in the conflict set labelled `soft`, after every hard line.
3. **Given** the same check reported twice at the same location, **When** the conflict set is built, **Then** it appears once.
4. **Given** the historical MG-593 prompt version (v1), **When** a repair turn is built, **Then** its text is byte for byte what it was before this feature.

### User Story 2 - Bounded and honest when there is no plan text (Priority: P2)

**Acceptance Scenarios**:

1. **Given** a reply that holds no MGL plan at all, **When** the repair turn is built, **Then** the rejected-plan part says that the reply held no plan, instead of quoting nothing.
2. **Given** a rejected plan longer than the quotation bound, **When** the repair turn is built, **Then** the quoted text is cut at the bound and the turn says how many bytes were left out.

### Edge Cases

- No soft advisories: the conflict set holds only hard lines and says "soft: none".
- An advisory with the same code and location as a hard reason is listed once, as hard.
- More distinct problems than the reason bound (20 per label): the extra ones are left out and the count left out is stated.
- Provider failures, refusals and truncation are never repaired (unchanged).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For prompt versions 2 and 3, the repair turn MUST carry, for each failed check, its code, location, full checker message (as stored, at most 300 bytes) and its hint (or the generic "a plan that passes this check" when the check has none).
- **FR-002**: The repair turn MUST quote the rejected plan text exactly as the model wrote it (the text the repair report compares against), at most 16 KiB; a longer text is cut at a UTF-8 boundary and the number of bytes left out is stated; a reply without plan text is stated as such.
- **FR-003**: The repair turn MUST list the minimal conflict set: every distinct (code, location) pair among the refusal reasons labelled `hard`, then every distinct pair among the advisories not already listed labelled `soft`; at most 20 lines per label, with the number left out stated.
- **FR-004**: The repair wording MUST be a new prompt catalogue entry `plan.repair` version 3; versions 1 and 2 and every earlier pin stay unchanged and available.
- **FR-005**: Prompt version 1 (MG-593) repair turns MUST stay byte for byte as before.
- **FR-006**: The repair request MUST still be recorded write-ahead before it is handed back for sending, and the one-repair-turn bound, the no-resend rule and the no-silent-switch rule stay unchanged.
- **FR-007**: The repair turn MUST NOT include anything the model did not send or the product's own checkers did not produce (no raw reply, no credentials, no file paths).

### Key Entities

- **Conflict set line**: label (`hard` | `soft`), check code, location.
- **Repair payload**: failed checks (code, location, message, hint), conflict set, rejected plan quotation, lint report.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the test scenario, 100% of failed checks appear in the repair turn with their message and hint, and the rejected plan appears in full (under the bound).
- **SC-002**: Every conflict-set line carries exactly one of the labels `hard` or `soft`, and no (code, location) pair appears twice.
- **SC-003**: The v1 repair request digest is unchanged, and all earlier prompt catalogue pins are unchanged.

## Assumptions

- "Minimal" means deduplicated and limited to the checks the reply actually failed or triggered; no search for a smaller unsatisfiable core is made (the checks are independent findings, not a constraint solver).
- The message is the checker text as the planner already stores it (sanitized, at most 300 bytes); "full" means it is no longer reduced to the code.
- The planner default prompt version (2) uses the new wording, so the studio and GUI flows get it without a setting; request digests of new repair turns therefore differ from earlier ones, which is the intended change.
- The grouped Music ids that were merged into this one (repair-turn group) keep their own acceptance; only AC-3 is in scope here.
