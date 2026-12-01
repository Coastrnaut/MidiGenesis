# Feature Specification: MG-492 Transcript controls

**Feature Branch**: `worktree-agent-afb2dbbf6867cc385` (spec directory `492-mg-492-transcript-controls`)

**Created**: 2026-11-30

**Status**: Draft

**Input**: User description: "MG-492 Transcript controls: show retention, delete, export exclusion and DPAPI portability limits in the UI (Qt Widgets, keyboard accessible, through the workspace writer queue, never direct DB access from the GUI). Acceptance: deleting a transcript leaves song, candidate, history and minimal audit intact."

**Design basis**: autocreator.md section 5 (transcripts default off, TTL and delete, "Windows-account-bound ciphertext not
portable by default", archive "excludes keys and raw transcripts by default", "explain that backups/exports may
retain prior copies") and section 4 (accessible names, keyboard navigation, visible focus). Builds on MG-491 (vault)
and MG-490 (audit rows).

## Clarifications

### Session 2026-11-30

Autonomous run: documented reversible defaults under the owner's standing instruction, not owner approvals. No owner
blocker.

- Q: What retention is proposed when keeping is first switched on? → A: 30 days (the dialog's initial value; the
  musician can change it 1..365 before applying).
- Q: How does the dialog reach the workspace without direct database access? → A: Through a transcript port with a
  direct implementation (tests, single-thread hosts) and a writer-queue implementation (studio); the dialog only calls
  the port.
- Q: How are confirmations made testable? → A: The dialog asks a replaceable confirmer (default: a modal question
  with "No" as the default button); tests install an always-yes or always-no confirmer.
- Q: Where is the export exclusion defined? → A: In the Qt-free core as one function listing the excluded tables
  (`provider_transcripts`, `transcript_settings`), which the MG-353 archive export must consult; the dialog text
  states it.
- Q: How are times shown? → A: As UTC text from the workspace (same form as other workspace times), with sizes in
  bytes; no locale-dependent parsing.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See and change what is kept (Priority: P1)

The musician opens "Transcripts" for the current project. It shows whether transcripts are kept (off by default), the
retention in days, and a plain explanation: text is encrypted for this Windows account and does not move to another
account or computer; transcripts are never included in project exports; older copies can remain in backups or exports
made earlier. The musician can switch keeping on or off and choose 1 to 365 days, using only the keyboard if wanted.

**Independent Test**: Open the controls on a new project: "off" is shown; enable with 14 days and apply; reopen the
project and the controls show "on, 14 days".

**Acceptance Scenarios**:

1. **Given** a new project, **When** the controls open, **Then** keeping is off and the explanation names encryption
   to this Windows account, no portability, export exclusion and residual copies.
2. **Given** the controls, **When** keeping is switched on with a retention and applied, **Then** the project stores
   that setting and a status line confirms it.
3. **Given** keyboard-only use, **When** tabbing through the controls, **Then** every control is reachable, named for
   screen readers and operable without a mouse.

---

### User Story 2 - Delete transcripts safely (Priority: P1)

The list shows each kept transcript as metadata only (when saved, when it expires, encrypted size, which exchange) and
never decrypts to show it. The musician deletes one, all, or the expired ones after confirming. The song, its
versions and history, candidates, and the minimal audit of every exchange are untouched.

**Independent Test**: In a project with versions, a candidate, audit rows and transcripts, delete one and then all
transcripts from the controls; afterwards every version, the candidate, every audit row and the stored music are
still present, and no transcript remains.

**Acceptance Scenarios**:

1. **Given** transcripts, **When** one is selected and deleted (confirmed), **Then** it disappears and nothing else
   changes.
2. **Given** a declined confirmation, **When** delete is chosen, **Then** nothing is deleted.
3. **Given** expired transcripts, **When** "delete expired" is chosen, **Then** only expired ones are removed and the
   count is reported.

### Edge Cases

- No transcripts: the list states it is empty; delete buttons are disabled.
- Storage error while applying or deleting: a status message states what failed and that nothing was changed.
- Read-only project (second instance): controls show the state but changes are disabled with a reason.
- The controls never show transcript text and never ask the cipher to decrypt.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The controls MUST show the keep setting (default off) and retention (1..365 days) and allow changing them.
- **FR-002**: The controls MUST explain: encrypted for the current Windows account, not portable to another account or
  computer, excluded from project exports, prior copies may remain in earlier backups/exports, and deletion does not
  affect music, history, candidates or audit.
- **FR-003**: The controls MUST list transcripts as metadata only and offer delete selected, delete all and delete
  expired, each behind a confirmation.
- **FR-004**: All changes MUST go through the workspace's transcript service on its writer path; the interface never
  touches the database directly.
- **FR-005**: The project export policy MUST mark transcripts (and their settings) as excluded, as a single queryable
  rule for the future archive export.
- **FR-006**: Every control MUST have an accessible name, keyboard focus and a mnemonic or tab order.
- **FR-007**: Deleting transcripts MUST leave revisions, branch heads, blobs, candidates, audit rows and attempts
  unchanged.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After deleting all transcripts, 100% of versions, candidates, audit rows and stored music remain, and 0
  transcripts remain.
- **SC-002**: 100% of interactive controls have an accessible name and are reachable by keyboard.
- **SC-003**: 0 decryptions are performed by the controls.
- **SC-004**: The export policy lists transcripts as excluded in 100% of queries.

## Assumptions

- The controls are a dialog opened from the studio (wiring into the final Round 3 shell menu is MG-4xx shell work);
  tests open it directly.
- The archive export itself is MG-353; this feature provides the exclusion rule it must use.
- Writer-queue use from the dialog blocks briefly on small local operations; long work is not involved.
