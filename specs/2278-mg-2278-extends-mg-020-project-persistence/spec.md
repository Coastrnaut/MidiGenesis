# Feature Specification: MG-2278 Extends MG-020 Project persistence

**Feature Branch**: `feat/spec-ahead-4` (spec directory `2278-mg-2278-extends-mg-020-project-persistence`)

**Created**: 2026-12-22

**Status**: Draft (spec-ahead: specify..analyze only)

**Input**: User description: "MG-2278 Extends MG-020 Project persistence (rule-8; R8-005). AC-1: keep the recovery journal
when declining recovery at the recovery screen. Test backlog.r8_005.ac01; planted: MG-020 behaviour reverted to its
passed state (declining deletes the journal), so the ask fails."

**Builds on**: MG-020 (project persistence, pass), MG-1632 (recovery offer keeps the journal on No, Escape and close;
Discard asks again), MG-346 (song workspace recovery question). Rule 8: MG-020 is not reopened.

## Clarifications

### Session 2026-12-22

Autonomous spec-ahead run: recommended documented defaults under the owner's standing instruction (decisions 311 and
323).

- Q: Is "Export..." on the song workspace question a decline? → A: No; it is its own choice. It writes only the
  exported file outside the workspace and then opens read-only, so the workspace stays unchanged; the test checks that
  as a regression, not as one of the three decline paths.
- Q: What does "unchanged" mean for a song workspace? → A: The song database file and the session marker keep their
  bytes, so the next open asks the recovery question again.
- Q: Does this feature add a new message or button? → A: No; the existing wording of MG-1632 and MG-346 stays. Any
  decline path found writing is fixed in place.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Saying "not now" to recovery never loses my unsaved work (Priority: P1)

After a crash the studio offers to restore the autosaved work. The musician is not ready (wrong song open, wants to look
first) and declines: No, Escape, or the window's close button on the question. The autosaved work stays exactly as it
was and is offered again at the next start. Only an explicit Discard that the person confirms removes it.

**Why this priority**: Declining is not deleting; the MG-020 behaviour as passed removed the journal on decline.

**Independent Test**: Leave a journal behind (simulated crash), start the studio, decline with each of No, Escape and
the close button; the journal's bytes are unchanged and a new start offers it again. The check itself is tried on an answer
given by code that removes the journal: it must see the loss. The behaviour of MG-020 as passed (declining deletes the journal)
is kept as a planted patch outside the repository; it is not run without the owner's yes (decision 484).

**Acceptance Scenarios**:

1. **Given** a recovery journal from a crashed session, **When** the person answers No, Escape or closes the question,
   **Then** the journal file is byte-identical afterwards and is offered again at the next start.
2. **Given** a song workspace whose last session did not close normally, **When** the person declines recovery (Open
   read-only, Escape or close), **Then** nothing in the workspace is written and the recovery question appears again at
   the next open.
3. **Given** the classic journal offer, **When** the person chooses Discard and then confirms, **Then** the journal is removed (the
   only way it goes). The song workspace question has no Discard; its choices are Recover, Open read-only and Export.
4. **Given** an answer by code that removes the journal without a question, **When** the same check looks, **Then** it reports
   the journal as gone.

### Edge Cases

- Discard followed by Escape, Enter (default Keep) or close on the confirmation: kept.
- A confirmed Discard whose delete fails: the journal keeps its bytes, and the status line says 'The recovery journal could not
  be deleted; it is kept.'; that text is made to stay by MG-4662. Until MG-4662 is built, "Kept the recovery journal for
  later; …" replaces it at once; the test here requires that it was shown, not that it stays.
- This feature covers the journal that was declined. Journals of later windows (recovery-2.mgj and so on) are MG-4355.
- The kept journal cannot be overwritten by the new window's autosave (it writes beside it under another name).
- A decision made by code (no person, for example the smoke test) keeps its MG-1632 meaning and is not the recovery
  screen; it is out of scope.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Declining recovery at the recovery screen (No, Escape, close) MUST leave the recovery journal
  byte-identical.
- **FR-002**: Declining recovery of a song workspace (Open read-only, Escape, close) MUST write nothing in the workspace:
  the song database file and the session marker keep their bytes. Export writes only its exported file.
- **FR-003**: A declined journal or workspace MUST be offered again at the next start or open.
- **FR-004**: At the classic journal offer, only a confirmed Discard MUST remove the journal. (A decision made by code, with
  no screen, keeps its MG-1632 meaning and is out of scope.)
- **FR-005**: The acceptance test MUST show that its check sees a removed journal; it runs offscreen, in scratch folders, with
  no provider contact.

### Key Entities

- **Recovery journal**: the autosaved state of a session that did not close normally.
- **Recovery screens**: the classic journal offer (dialog title "Recover") and the song workspace question (dialog
  title "Recover song").
- **Decline**: No, Escape or close on the recovery question (Open read-only for a song workspace).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of decline paths (3 classic, 3 workspace) leave the journal or workspace bytes unchanged.
- **SC-002**: 100% of declined journals are offered again at the next start.
- **SC-003**: The check reports a removed journal as gone in every run.

## Assumptions

- MG-1632 already gives this behaviour in the studio; MG-2278 adds the acceptance test of record for R8-005 over both
  recovery screens, and fixes any decline path the test finds that still writes.

## Notes

- Size: about 1 h. The whole feature lives in the studio window (tests/gui on mg_studio_tests; any fix in src/gui), so
  it is scheduled on the studio window slot; no Qt-free core part.
