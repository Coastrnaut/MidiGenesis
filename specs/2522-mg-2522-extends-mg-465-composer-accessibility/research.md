# Research: MG-2522

## R1 Where the lock words come from
- Decision: `regionLockWords(const std::vector<RegionLock>&, const NoteItem&)` in mg_core pianoroll returns the words and
  whether the lock is full. A note is protected when the lock covers its track and its sounding interval
  [start, start + max(duration, 1)) overlaps [lock.start, lock.end) and the lock's kinds include notes (MG-443 rule).
- Full locks (aspect "all") win over time/edit locks; among equals, the first by id order (locks are stored sorted).
- Rationale: same protection rule as the edit path, so the spoken state matches what is refused.
- Alternative rejected: fold region locks into `NoteItem::locked` in the scene: it would change drawing and the lock
  cue goldens of every view.

## R2 Read-only item
- Decision: after naming, a fully region-locked note gets `states.locked = true` in the roll's access state, so the item
  is read-only and not selectable; the name gets the region words instead of the plain ", locked".

## R3 Announcement of roll refusals
- Decision: MainWindow connects `LayeredRollWidget::editRefused(code, message)` to the alert center: AlertKind::Edit,
  assertive, text "<message> Selected: <note words>. <next step>" (no "Selected" part when nothing is selected). The
  note words are computed from the scene with `describeNote` (the access state is only filled while a screen reader is
  active). The source of the announcement is the status bar, as for every MG-537 alert, so focus never moves.
- Next steps by code: pianoroll.track_locked; pianoroll.note_locked and region refusals ("region:" in the message or
  code lock.*); pianoroll.out_of_scope / pianoroll.no_edit_scope; others general (spec clarifications).

## R4 Approval refusal
- Decision: ApprovalInboxPanel emits `refused(text)` from decide() on failure; StudioShell's approvals host posts it
  (Approval, assertive). Text: "Not approved: <reason>. Choose Refresh to read the inbox again, then decide the items
  that still wait." ("Not rejected" for Reject.)

## R5 Narrow tab strip
- Decision: the check resizes the composer dock to 320 px, focuses the tab bar and sends the Right arrow (Ctrl+Tab is the window's Studio | Panels switch in keyboard.md); QTabBar moves to
  the next tab and QTabBar scrolls it into view. Visible part = the bar rectangle minus its scroll buttons.
