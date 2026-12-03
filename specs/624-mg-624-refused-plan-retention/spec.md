# Feature Specification: Refused plan retention

**Feature Branch**: `feat/mg-624-refused-plan-retention` (spec dir `624-mg-624-refused-plan-retention`)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "MG-624 Refused plan retention: Store a refused LLM plan's MGL text as a local draft next to its refusal reasons, with the same retention and privacy as other drafts, viewable and repairable by the person (research EP-26). Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: A refused AI song run's workspace holds the MGL text the reason line numbers point into; it is excluded from the portable archive by default; nothing is resent automatically. Preserve existing functionality and approved Round 4 decisions."

**Evidence**: research lab `docs/lab/p1/RESULTS.md` finding F-P1-2 and proposal EP-26, `docs/lab/engineering-plan.md`,
`docs/round5/research/song-craft-register.md` (MG-624 row). In pilot P1 half of the local-model plans were refused after
their single repair turn; the song workspace kept only the reason codes and line:column positions, so the refused plan
could not be studied or repaired by hand.

**Predecessor divergence**: the plan names MG-623 as a conservative predecessor. This feature touches the MG-593 plan
attempt records, the workspace backup/archive scrub and the AI song flow's refusal report; it does not depend on MG-623
output and is built before MG-623 is recorded. It shares two files with MG-614 (specialist roles in the AI song flow):
the studio's AI song flow and the test registration list. MG-614 was merged first; MG-624's edits there are additive
(the refused-plan view and its tests) and leave MG-614's role staging unchanged (file list in plan.md).

## Clarifications

### Session 2026-12-03

Answered autonomously with documented, reversible defaults (Round 5 agent rule); no owner blocker found.

- Q: Should the refused text live in the checkpoint draft bundle (per branch) or beside the refusal record of the plan attempt? → A: Beside the refusal record: a draft referenced by the attempt's result record (identical texts are stored once), saved together with the refusal; the attempt is workspace-wide (not per branch) like the MG-593 records, and checkpoint draft bundles are archived whole, so they cannot be excluded per key.
- Q: How is the text kept out of the portable archive while other drafts are archived? → A: The record marks its text as a local-only draft; the archive's snapshot step removes local-only draft texts by default (a named exclusion listed in the snapshot manifest, like the transcript exclusion), an explicit request keeps them; local backups keep them by default.
- Q: What does a passing repair do? → A: It stores the repaired plan as the attempt's proposal (provenance marked repaired by the person), so the existing plan review and approval apply unchanged; an invalid repair stays refused with the new reasons and the latest edited text.
- Q: Which reply's text is kept when both replies of an attempt fail? → A: The last (repair-turn) reply, because the stored reasons describe it; the first reply's reasons existed only in the repair request, as before.
- Q: How is the acceptance demonstrated? → A: Qt-free core tests with a mock provider (refusal keeps text, line numbers in range, repair invalid/valid, person-only, zero extra sends, reopen sends nothing), a workspace test exporting a real archive (excluded by default, included on request, backup keeps it), and a studio test of the step panel's refused-plan view (view, edit, check again, without a visible window).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The refused plan is kept beside its reasons (Priority: P1)

A person (or the research harness) asks the connected model for a song plan. The reply, and the reply to the one repair
turn, fail the deterministic plan checks, so the attempt is refused. The song workspace now holds the MGL text of the
refused reply together with the refusal reasons, so every reason's line:column points into stored text. The text is
saved before the refusal is shown, and nothing is sent again.

**Why this priority**: it is the defect the research measured; without the text a refusal cannot be diagnosed.

**Independent Test**: run the planner with a mock provider whose two replies are invalid MGL; read the attempt back from
the workspace; the refused text is present and each reason's line number is within that text.

**Acceptance Scenarios**:

1. **Given** a plan attempt refused after its repair turn, **When** the attempt is read back (also after reopening the
   song), **Then** it holds the MGL text of the last refused reply and the reasons whose positions point into it.
2. **Given** a refused reply that contains no MGL at all (or is over the size bound), **When** the attempt is stored,
   **Then** no text is stored, the reasons say so, and the raw reply is still never stored.
3. **Given** a refused attempt, **When** the person reopens the song, **Then** no request is sent and the flow shows the
   refusal with a way to view the kept text.

---

### User Story 2 - The person views and repairs the refused plan locally (Priority: P1)

Where the studio reports the refusal (the "Compose with AI" step panel), the person opens the refused plan, sees the
text with its reasons, edits it, and checks it again locally. Each check is saved before its result is shown. A plan that
passes becomes the attempt's proposed plan (marked as repaired by the person) and continues to the normal plan review
and approval; nothing is sent to any model.

**Why this priority**: viewing without repair still leaves the person stuck; repair is the second half of EP-26.

**Independent Test**: refuse an attempt (mock), save an edited text that still fails (reasons updated, text kept), then
a valid edit; the attempt becomes proposed with the person-repaired mark and can be approved; the mock provider received
exactly the two original requests.

**Acceptance Scenarios**:

1. **Given** a refused attempt, **When** the person saves an edited text that is still invalid, **Then** the edited text
   and its new reasons are stored and shown, the attempt stays refused.
2. **Given** a refused attempt, **When** the person saves a valid edited text, **Then** the attempt is proposed, marked
   repaired by the person, and the flow moves to plan review.
3. **Given** any repair, **When** it is checked, **Then** no provider is contacted.
4. **Given** a non-person actor (a role, the system), **When** it tries to repair, **Then** it is refused.

---

### User Story 3 - Refused text stays local by default (Priority: P2)

The person exports the song as a portable archive. Refused plan texts (and unaccepted repair texts) are left out unless
the person explicitly asks to include them; the refusal reasons and the rest of the song stay. Local backups keep them,
like other drafts.

**Why this priority**: refused model output is unreviewed and may hold text the person would not share.

**Independent Test**: export an archive of a workspace with a refused attempt; the archive snapshot has no refused
text, its manifest lists the exclusion, and the reasons remain; an explicit include keeps it; a local backup keeps it.

**Acceptance Scenarios**:

1. **Given** a refused attempt, **When** an archive is exported with defaults, **Then** the refused text is absent from
   the archive, the exclusion is listed in its manifest, and reading the imported attempt says the text is not in this
   copy.
2. **Given** the same, **When** the person explicitly includes local drafts, **Then** the text is present.
3. **Given** a person-accepted repaired plan, **When** archived, **Then** the accepted plan stays (it is the person's
   musical work).

### Edge Cases

- Read-only workspace: nothing is stored; the refusal outcome is not stored either (existing behaviour), repair is
  refused with the read-only error.
- Repair of an attempt that is not refused (proposed, uncertain, provider failed, unknown id): refused with a clear code.
- Repair text empty or over 64 KiB: refused before storing.
- Repair of a refused attempt whose text was removed by an archive: allowed (the person may type a new plan).
- The same text stored twice: stored once.
- Store failure while saving: the refusal/repair is not shown as saved; the error is shown.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When a plan attempt is refused, the system MUST store the MGL text of the refused reply (the text the
  stored reasons' positions refer to) in the song workspace in the same transaction as the refusal record, before the
  refusal is returned for display.
- **FR-002**: The stored text MUST be bounded (at most 64 KiB, the existing reply bound) and MUST be only the extracted
  MGL; the raw reply MUST still never be stored.
- **FR-003**: Reading plan attempts MUST return the refused text with its reasons, and report when the text is not in
  this copy (for example after an archive import).
- **FR-004**: The person MUST be able to save an edited text for a refused attempt; the system MUST check it locally with
  the same deterministic checks as a model reply, store the text and the new reasons before showing them, and make the
  attempt proposed (marked repaired by the person) when it passes.
- **FR-005**: Only the person may repair; no provider is contacted by viewing, checking or repairing, and no request is
  resent automatically on refusal or reopen.
- **FR-006**: Portable archives MUST leave out refused and unaccepted repair texts (local-only drafts) by default and list
  the exclusion in the archive's snapshot manifest; an explicit request MUST include them. Local backups MUST keep them
  by default. A local-only text that is also referenced by a checkpoint is never removed from a copy. The exclusion is
  visible to the person in two places: the archive's snapshot manifest lists it by name (`local_only_drafts`, next to
  the transcript exclusion), and in a song imported from such an archive the refused-plan view says the text is not in
  this copy because portable archives leave it out. The include is an explicit option of the archive export request
  (default: excluded). As built, the studio's "Export Portable Archive" command always uses the default and offers no
  include choice, and its result message names only the transcript exclusion; the include is exercised by the workspace
  archive test.
- **FR-007**: The studio MUST show the refused text with its reasons (codes, positions, messages) where the refusal is
  reported, as text (not colour alone) and reachable by keyboard, with edit, "Check again" and close actions.
- **FR-008**: The research harness's refused aisong run MUST report that the refused text was kept (its content hash
  and size) in its output.
- **FR-009**: Existing behaviour MUST stay: accepted and offline plans, repair-turn limit, uncertain-request handling,
  adoption, existing archive transcript policy and archive manifest format. Keeping, viewing and repairing a refused
  plan MUST NOT create a revision, change a branch head or touch locks; only the person's later approval (the existing
  MG-593 adoption) does.
- **FR-010**: A plan that passed a person's repair MUST be told apart from model output wherever a plan source is shown:
  the stored plan provenance carries a "repaired by the person" mark (kept through approval and adoption, absent from
  every other record so earlier records are unchanged), and the studio's step status and plan card name the source as
  the original provider and model followed by "(refused plan repaired by you)", also after reopening the song.

### Key Entities

- **Plan attempt** (existing, MG-593): request events, one result event, optional adoption. Gains a refused text
  reference on refusal and zero or more person repair records.
- **Refused plan text**: the extracted MGL text of the refused reply; a local-only draft of the workspace, owned by the
  person, referenced by the refusal record.
- **Repair record**: who repaired (person), the edited text (local-only draft), the new reasons, and when valid the
  proposed plan and its draft.
- **Local-only draft exclusion**: the named archive exclusion that removes local-only draft texts from a portable copy.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In 100% of refused attempts whose reply contains MGL, every reason with a line number points to a line
  that exists in the stored text.
- **SC-002**: A default portable archive of a workspace with refused attempts contains 0 refused texts; an archive with
  the explicit include contains all of them.
- **SC-003**: Refusal, reopen, view, check and repair send 0 provider requests beyond the original attempt's requests.
- **SC-004**: A person can go from a refused plan to plan review in one edit and one "Check again" action.

## Assumptions

- "Same retention and privacy as other drafts": the text is a workspace draft kept until the person removes the song
  (no automatic expiry, like checkpoint drafts), never sent anywhere, holds no credential, and is kept by local backups.
- Only the last refused reply's text is kept (the one the stored reasons describe); the first reply's reasons were sent
  in the repair turn and are not stored, as before.
- The repaired plan keeps the person's brief fields exactly as model replies do.

## Non-goals

- No automatic re-ask with the repaired text, no new lint rules (MG-623/EP-24), no prompt changes (EP-23).
- No storing of raw replies or transcripts; no change to the transcript vault.
- No change to the archive manifest format or transcript policy.
