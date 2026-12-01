# Feature Specification: MG-569 Owner walkthrough protocol

**Feature Branch**: `569-mg-569-owner-walkthrough-protocol`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-569 Owner walkthrough protocol: Provide concise personal audition and usability checklist, no required participant study. Acceptance: Owner feedback if provided; unperformed human work labeled pending."

**Dependency and divergence**: Depends on MG-568 (keyboard-only journey and owner checks KB1, NR1..NR5, HC1..HC3,
FP1). Builds on the MG-315 evaluation protocol (W1..W8, record form, evidence classes, forbidden wording, owner decision
OD-E1: no human-participant study) and on the owner validation guide (`docs/guides/owner-validation.md`) with its
scripts in `scripts/owner/`. No owner feedback has been given for Round 3 at the time of writing.

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. Owner blocker by design:
performing the walkthrough and giving feedback (owner-only real validation).

- Q: Does the checklist replace the MG-315 W scripts or the owner validation guide? → A: No; it is the single entry point and links to them (W1..W6 in protocol.md, KB1/NR/HC/FP1 in keyboard-journey.md, scripts in owner-validation.md); their steps are not copied.
- Q: Where do audition notes go, given W8 in protocol.md is also an audition? → A: Part A items AU1..AU4 refine W8 into four short items; a run of Part A may be recorded as `W8-<date>.md` (MG-315 form) or `AU<n>-<date>.md`; both are accepted by the checker.
- Q: How is owner feedback that arrives outside a record (for example in chat) recorded? → A: As an entry in the owner feedback section with the date, source "owner message <YYYY-MM-DD>" and the owner's words; an agent never paraphrases it into a general claim.
- Q: Which time estimates are used? → A: Rough planning estimates per part (A 20 min, B 40 min, C 30 min without Narrator / 60 min with, D depends on hardware); labelled as estimates, not measurements.
- Q: May this feature edit `docs/guides/owner-validation.md` to point back to the checklist? → A: No (found during implementation): the file is recorded as MG-299 real-validation evidence with a SHA-256 digest in the ledger, and `governance.final_reconcile` fails when it changes; the checklist links to the guide instead, and the lead may add the reverse pointer when re-recording.
- Q: Is the checker allowed to run the owner scripts? → A: No; it only checks that the referenced files exist (dry runs stay with `governance.owner_scripts`).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The owner can audition and try the studio in one sitting with one short checklist (Priority: P1)

The owner opens one page, sees what to prepare, then follows short numbered items: listen to a first song, note what
sounds unfinished, request one revision and compare it with the original, and optionally hear it on a MIDI device or in
a DAW; then the usability journeys, the accessibility checks and the hardware checks, each pointing to the existing
detailed script instead of repeating it. Each part states roughly how long it takes.

**Why this priority**: The acceptance asks for a concise personal audition and usability checklist; without one entry
point the owner faces four documents and dozens of steps.

**Independent Test**: The checklist lists every item with an ID, what to do, what to write down, the detailed script it
points to (an existing file) and a status; a checker fails when a referenced file is missing.

**Acceptance Scenarios**:

1. **Given** the checklist, **When** the owner opens it, **Then** it lists preparation, four parts with time estimates, and every item has an ID, an action, a "write down" field, a reference and a status.
2. **Given** an item refers to a script or document, **When** the checker runs, **Then** the referenced path exists in the repository.

---

### User Story 2 - Unperformed human work stays pending; owner feedback is recorded only when given (Priority: P1)

Every item is `pending` until the owner fills a record. When the owner gives feedback (in a record or directly), it is
written in the owner feedback section in the owner's words with the date and the record reference; until then the
section says no feedback has been given.

**Why this priority**: This is the acceptance wording ("owner feedback if provided; unperformed human work labeled
pending").

**Independent Test**: The checker requires every item status to be `pending`, `not performed (reason)` or `performed
(see records/<file>)` with an existing record file, requires feedback entries to cite a record or a dated owner message,
and rejects participant-study wording and human-result claims.

**Acceptance Scenarios**:

1. **Given** no records, **When** the checker runs, **Then** every item is pending and the feedback section states that no feedback has been given.
2. **Given** a feedback entry without a date and source, **When** the checker runs, **Then** it fails.
3. **Given** text claiming that users or participants found something, **When** the checker runs, **Then** it fails.

---

### User Story 3 - The checklist reuses the owner validation guide without duplication (Priority: P2)

The hardware and installation part reuses the owner validation guide and its scripts. No script instructions are
copied. (The guide itself is digest-pinned evidence and is not edited; see Clarifications.)

**Independent Test**: The checklist links to the guide and names each script in `scripts/owner/` that exists.

### Edge Cases

- A check needs hardware or a tool the owner does not have (GPU console session, Hyper-V, MIDI device, Narrator, FastPass): the item becomes `not performed (reason)`, never a pass.
- The owner stops halfway: completed items have records; the rest stay pending.
- The owner wants to give feedback without a full record: allowed as a dated owner note in the feedback section.
- A referenced script is renamed or removed: the checker fails until the checklist is updated.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One checklist document MUST give preparation steps and four parts: A personal audition, B usability, C accessibility, D hardware and installation, each with a time estimate.
- **FR-002**: Every item MUST have an ID (AU<n>, US<n>, AC<n>, HW<n>), an action, what to write down, a reference to the detailed script or document, and a status.
- **FR-003**: Part B MUST reference MG-315 W1..W6, Part C the MG-568 owner checks (KB1, NR1..NR5, HC1..HC3, FP1), Part D the owner validation scripts (`gpu-console-check.ps1`, `hyperv-clean-vm.ps1`, `midi-device-check.ps1`), without copying their steps.
- **FR-004**: Every item status MUST be `pending` unless a record file exists (`performed (see records/<file>)`) or a reason is given (`not performed (reason)`).
- **FR-005**: A record form (MG-315 fields, evidence class owner-walkthrough) and record naming MUST be given.
- **FR-006**: An owner feedback section MUST state that no feedback has been given, or list entries each with a date and a source (record file or dated owner message); feedback is the owner's own judgement and is never generalised.
- **FR-007**: The checklist MUST link to the owner validation guide. (Amended during implementation: the guide is pinned by a recorded real-validation digest of MG-299 in the ledger, which only the lead may re-record, so the guide is not edited here; the reverse pointer is left to the lead.)
- **FR-008**: A checker registered in CTest (with a negative self-test) MUST validate structure, statuses, referenced paths, feedback entries, forbidden wording, e-mail addresses and user-profile paths.
- **FR-009**: The document MUST state that no human-participant study is required and that a walkthrough is one person's observation.

### Key Entities

- **Checklist item**: ID, part, action, write-down, reference, status.
- **Owner feedback entry**: date, source (record or owner message), the owner's words, decision taken (optional).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The whole checklist fits on one page of at most about 150 lines and every part has a time estimate.
- **SC-002**: 100 % of referenced files exist; 100 % of items are pending while no record exists.
- **SC-003**: 0 human results or feedback entries appear without a record or dated owner source.
- **SC-004**: The checker's self-test detects every planted defect class.

## Assumptions

- The owner is the only planned human evaluator (OD-E1); a session with someone else stays optional under the MG-315 consent rules and is not part of this checklist.
- Records go to `docs/round3/evaluation/records/` with the existing naming; checklist-only items use `<ID>-<YYYY-MM-DD>.md`.
- No owner feedback exists for Round 3 now; the section starts with that statement.
- The A/B audition panel (MG-500) is not in the studio windows yet, so the audition item compares through the composer workbench (Audition candidate / Audition current).
