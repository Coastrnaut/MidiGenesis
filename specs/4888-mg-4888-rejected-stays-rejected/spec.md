# Feature Specification: A rejected proposal stays rejected at every door

**Feature Branch**: `feat/mg-4887-4889-mcp-true-music` (ledger id MG-4888)

**Created**: 2026-12-25

**Status**: Draft

**Input**: MG-4888: a proposal rejected through any door cannot be promoted through any door; older rejections made on the
command line count too. Evidence: research SWEEP-AE, finding AE-1 (lost work).

## Background (facts at c4f3744e99)

- `studio proposals reject` writes the record `studio.proposal.rejected`; the studio window writes `candidate.rejected`.
- The check before every promotion looks only for `candidate.rejected`. After a rejection on the command line, the window,
  `studio branch promote`, `midigenesis_ws promote` and the assistant's `song.promote` still put the version into the song.
- After a rejection in the window, `studio proposals list` still shows the proposal as "staged".

## Clarifications

### Session 2026-12-25

Autonomous run: each answer is a documented, reversible default, not an owner approval.

- Q: Which records does `studio proposals reject` write? → A: Both: the window's record, so that every reader of rejections knows
  it, and its own proposal record as today, so that older programs and scripts still see the state. Both in one step.
- Q: What does the proposal list say after a rejection was withdrawn in the window? → A: "staged" again, so that the proposal can
  be accepted; it was never put into the song.
- Q: May a damaged rejection record let a version through? → A: No. For the promotion check the kind of the record decides, not
  its content.
- Q: And how does the person get out of a rejection whose record is damaged? → A: As out of any other: the lists show the version as
  rejected, without a reason, and Restore in the window withdraws it. The damaged record stays in the history.
- Q: Does an ordinary merge of the rejected version's branch count as promotion? → A: No, as MG-2011 decided. It is named as an
  open point for the lead.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Rejected on the command line, refused everywhere (Priority: P1)

The person rejects a proposal with `studio proposals reject`. Later somebody asks to promote the same version, in the
window, on either command line or through the assistant. Each time the answer is a refusal, and the song is unchanged.

**Why this priority**: today the rejected music gets into the song and nobody is told.

**Independent Test**: reject by command, then promote through each door; each is refused and the song's version is the same.

**Acceptance Scenarios**:

1. **Given** a proposal rejected with `studio proposals reject`, **When** it is promoted by the window's promotion step, by
   `studio branch promote`, by `midigenesis_ws promote` or by `song.promote`, **Then** each refuses with
   `ws.promote.rejected` and the head of main is unchanged.
2. **Given** a song in which an older program recorded the rejection on the command line, **When** the version is promoted
   through any of these doors, **Then** each refuses in the same way.
3. **Given** a proposal rejected in the window, **When** it is promoted through any of these doors or accepted with
   `studio proposals accept`, **Then** it is refused and the head of main is unchanged.

---

### User Story 2 - The list tells the truth (Priority: P2)

The person rejects a proposal in the window and then lists the proposals on the command line. The list says "rejected", with
the reason that was given.

**Why this priority**: a list that says "staged" invites the person to decide again.

**Independent Test**: reject in the window's way, list on the command line.

**Acceptance Scenarios**:

1. **Given** a proposal rejected in the window with a reason, **When** the proposals are listed, **Then** its state is
   "rejected" and the reason is shown.
2. **Given** a proposal rejected on the command line, **When** the window reads its rejected versions, **Then** the version is
   among them with its reason, also when an older program wrote the rejection.

---

### User Story 3 - A rejection can still be withdrawn (Priority: P2)

The person reinstates the version in the window. It can be promoted again, and the lists say so.

**Why this priority**: a rejection is a decision that the person may change (MG-509); it must not become a trap.

**Independent Test**: reject by command, reinstate, list, promote.

**Acceptance Scenarios**:

1. **Given** a proposal rejected on the command line and then reinstated, **When** the proposals are listed, **Then** its state
   is "staged"; **When** it is promoted, **Then** the promotion succeeds.
2. **Given** a reinstated proposal, **When** it is promoted in the window, **Then** the list says "accepted".

### Edge Cases

- A dry run of `studio proposals reject` records nothing, and the version can still be promoted.
- A crash while the rejection is stored leaves either no rejection or a complete one, never one that only some doors know.
- A proposal that was accepted stays "accepted", whatever is recorded about the version later.
- A version that is no staged proposal is judged as before.
- A second rejection of a version that is already rejected is refused as before.
- A rejection whose record is damaged is still a rejection: the kind of the record decides, for the promotion check and for the
  lists. No reason is shown, and the person can withdraw it in the window. A damaged withdrawal opens nothing: neither the lists nor the promotion
  check take it (MG-2900 brings both to one reader).
  The promotion check still accepts it by its kind, because only the person's Restore writes that kind; until Restore is used
  again, which brings the lists back in line, the lists say rejected while a promotion goes through.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio proposals reject` MUST record the rejection that the window records, together with its own proposal
  record, in one step: both are stored or neither.
- **FR-002**: The check before a promotion MUST refuse a version whose newest decision is a rejection, whether that rejection
  was recorded by the window or, also by an older program, by the command line. Code and message stay as they are:
  `ws.promote.rejected`, "version <id> was rejected; reinstate it before promoting it".
- **FR-003**: A refusal MUST store nothing in the song: the head of main is unchanged.
- **FR-004**: `studio proposals list`, `show`, `check`, `accept` and `reject` MUST read both kinds of rejection and the
  withdrawal of a rejection. An accepted proposal stays accepted.
- **FR-005**: The window's list of rejected versions and the storage clean-up MUST mark versions that the command line rejected,
  also with an older program's record alone.
- **FR-006**: After the withdrawal of a rejection, promotion MUST work through every door, and a promotion in the window MUST
  record the proposal as accepted.
- **FR-009**: A version whose only rejection record is damaged MUST be shown as rejected by the window and by the command line, without a
  reason, and the person MUST be able to withdraw that rejection in the window; afterwards FR-006 holds.
- **FR-007**: No approval, lock or private mark is weakened: nothing that is refused today is allowed by this feature.
- **FR-008**: The feature runs offline: no provider or network call.

### Key Entities

- **Rejection**: the person's decision against a version; it keeps the music and can be withdrawn.
- **Proposal**: a version that a role staged, with its state: staged, accepted or rejected.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 ways of rejecting (command line, older command line record, window) times 4 doors of promotion: 12 of 12 refused,
  the head of main identical each time.
- **SC-002**: After a withdrawal, the version is promoted on the first try.
- **SC-003**: The lists of the command line and of the window agree on the state in every tested case.
- **SC-005**: For a damaged record of each kind (window, command line): every door refuses, both lists say rejected, and one withdrawal in
  the window opens the promotion: 2 of 2.
- **SC-004**: The answers of `studio proposals reject` are the same as before.

## Assumptions

- Promotion means putting a chosen version into a branch. An ordinary merge of another branch stays as MG-2011 left it.
- There is no command that withdraws a rejection; the window does it. A command for it would be a new public command.
- MG-2011 has the promotion check; this feature widens which records it reads. Its spec folder is not changed.
