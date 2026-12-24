# Feature Specification: A merge limited to a track or bars keeps the rest of the draft mergeable

**Feature Branch**: `fix/mg-4263-limited-merge` (spec folder `specs/4263-mg-4263-limited-merge-keeps-the-rest`)

**Created**: 2026-12-23

**Status**: Draft

**Input**: MG-4263 (HIGH; extends MG-3559, the merge's note numbers, MG-508, the partial acceptance of a candidate, and
MG-4159, a merge names what it leaves out). Found by research, repeated twice (group R51, page
`docs/lab/research-review-audit/false-success.md` point 1 on research/paper; script `MidiGenesis-tmp/research-r/u51/m3.py`).
A merge limited to one track or to some bars takes that part and records the whole draft as merged. A later full merge then
says the draft is "already part of the branch", or brings only the draft's newer changes and an empty left-out list. The
changes that the first merge left out never arrive, and nothing says so. The command line (`studio branch merge --track`,
`--bars`), the studio's merge window ("Active track only", "Bar range"), the MCP tools and proposals that merge, and a
candidate promotion with a scope all reach it.

## Clarifications

### Session 2026-12-23

Resolved with documented defaults (autonomous run; the lead's defaults of 2026-12-23 where given; reversible):

- Q: What fingerprint of an item's value does the memory of decided items keep? (Replaced in the third round: no value is kept, the two versions of the merge are named instead.) → A: A hash of the item's stored form including its position (for a note its track, start, length, pitch and velocity), so a moved note is a changed value; never the value itself.
- Q: How do the preview and the reply name items brought back from an earlier limited merge, and items the check cannot settle? → A: Two lists beside `taken` and `left_out`: `earlier_partial` and `unclear`, each entry an item and a reason, plus the version of the earlier merge.
- Q: What happens when the person removes a draft that still has something left over? → A: The removal names what would be lost (the left-over changes by track and bars) and needs a separate yes; the draft cleanup never offers it.
- Q: When is an item of an older limited merge "unclear"? → A: When the earlier merge's result holds a value that is neither its first parent's nor the draft's, or one of the three versions cannot be read; such an item is asked, never taken or kept by a guess.
- Q: What does a later merge compare against for the parts an earlier limited merge took? → A: What a limited merge
  took counts as merged; for those parts the draft version at that merge is the base of comparison, so a later change or
  deletion on main stands; a draft change after that merge is taken when main is unchanged and asked when main changed
  it too; the rest keeps the old common value (lead rule, 2026-12-23, after reader C's fault 1).
- Q: Where does the memory of decided items travel? → A: In the song's stored versions only; it is left out of every exported file (project file, MIDI, MusicXML). The existing memory of merged versions travels in the exported project file today; that is named in the plan and left unchanged.

Second round, after the code of T016, T020, T025 and T038 to T046 (documented defaults; reversible; the lead may overrule):

- Q: Do a portable archive, a backup and the canonical JSON output hold the memory of decided items? → A: Yes. Archive and backup hold every stored version unchanged, and the canonical JSON is the stored version byte for byte (its hash names the version). It is only version ids, item names and numbers. Project files and export folders leave it out.
- Q: Does leaving an item out again hold after a merge that completes the draft? → A: Yes. An item that an earlier limited merge left behind and the person leaves out again counts as decided, also when that later merge is recorded as complete; it is asked again only when the draft changes it.
- Q: What do a merge of the song back into its draft, and an undone limited merge, do to the rest? → A: Neither loses anything. A merge of the song into the draft keeps the draft's left-over changes; after an undo the parts that merge took no longer count as taken, and a later merge brings all.
- Q: What does the cleanup do when it cannot tell whether a draft still has something left over? → A: It protects the draft with the reason `rest_unknown`, exactly as with a known rest.
- Q: How does a person remove a draft with something left over on the command line? → A: With the confirmation code of the preview and a second flag, `--lose-unmerged`; without it the removal is refused with `ws.cleanup.left_over`, naming the changes, and nothing is removed.

Third round, after an independent reader found four more ways to lose or overwrite work (documented defaults; reversible):

- Q: Which answers of a limited merge are remembered? → A: All of them: keep current, take incoming, take base and a typed value. The question is settled between main's version and the draft's version at that merge. Only a question that could be answered with "keep current" alone (a locked item) stays open and is asked again.
- Q: What is remembered when one draft version is merged in part more than once? → A: Each limited merge by itself, with the version of main and of the draft at that merge and the items it settled. Undoing one of them forgets that one and no other.
- Q: By which number is a settled track or note known, when main and the draft count differently? → A: By its number in the draft's version. An item the draft does not have (it removed it) is known by its number in main.
- Q: What does a limited merge without such a memory mean (written by a program before this feature was finished, or read back from a project file)? → A: The memory is worked out again from the versions of that merge and its scope. When one of these versions cannot be read, the merge is named as unclear and nothing is taken for granted.
- Q: Which undone merges does this feature cover? → A: Undone limited merges that this program wrote. An undone complete merge, also a limited one that took everything the draft had left, and an undone limited merge of an older program are MG-4371.

Fourth round, after a third independent reader (documented defaults; reversible):

- Q: What happens to a change that only a lock of main kept out, when the whole draft was merged? → A: Being locked is no decision.
  The change stays in the draft and is named (`locked`), the draft counts as taken in part, and after unlocking the next merge brings
  it. The same holds for a merge that an older program wrote: the item is named `earlier_partial` then.
- Q: Can the person leave a whole track out again that an earlier merge left behind? → A: Not in the window's table; it has rows for
  notes and settings. The window says that the track is taken as a whole.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The rest of a draft can still be merged (Priority: P1)

A person has a draft with a change on two tracks. They merge only the first track into main. Later they merge the whole
draft. The second track's change arrives then, and the first track's change is not taken twice or asked about.

**Why this priority**: today the second track's change is lost to every later merge, and the full merge looks complete.

**Independent Test**: a draft changes one note on track 1 and one on track 2; merge `--track 1`; then a full merge takes
the track 2 change and nothing of track 1; the same with `--bars` and with the merge window.

**Acceptance Scenarios**:

1. **Given** a draft with changes on tracks 1 and 2, **When** the person merges `--track 1` and then the whole draft,
   **Then** the second merge takes the track 2 change and the first merge's track 1 change is neither taken again nor a
   conflict.
2. **Given** a draft with changes in bars 1-2 and bars 5-6, **When** the person merges `--bars 1-2` and then the whole
   draft, **Then** the second merge takes the bars 5-6 change.
3. **Given** the same draft in the merge window, **When** the person merges "Active track only" and then the whole song,
   **Then** the window takes the rest in the second merge.
4. **Given** a limited merge, **When** the draft gets one more change and the person merges the whole draft, **Then** the
   merge takes both the new change and the change the first merge left out.
5. **Given** a draft whose changes all lie inside the limited scope, **When** the person merges it limited and then in
   full, **Then** the full merge is refused as having nothing to merge, as today (the draft was merged completely).
6. **Given** a `--track 1` merge that took note A (and a new note), **When** the person sets A back, changes it to a third
   value or deletes the new note on main and then merges the whole draft, **Then** main's edit stands without a question
   and only the rest arrives; **When** the draft changes A again, **Then** A is taken if main left it as merged and is a
   conflict if main changed it too.
7. **Given** two limited merges of one draft version (track 1, then track 2) while a third change stays behind, **When** the
   person undoes the second merge and merges the whole draft, **Then** the track 2 change arrives, what track 1 brought is
   not taken again, and between the undo and that merge the cleanup does not offer the draft.
8. **Given** a `--track 1` merge that took note A, **When** the person sets A back on main, merges main into the draft and
   then the whole draft into main, **Then** A keeps main's value in both songs without a question; **When** the draft changed
   A too before main came in, **Then** A is a question.
9. **Given** a track that has another number on main than in the draft, **When** a limited merge took it and main changed it
   since, **Then** the whole merge leaves main's change as it is; a further track of the draft that happens to have main's
   number is named as left behind and arrives with the whole draft.

---

### User Story 2 - The first merge names what stays in the draft (Priority: P1)

A person merges a track or some bars. The reply (and the window) lists what stays in the draft: the other tracks and bars
with changes. A scope that holds no change, or a track or bars the song does not have, names the real reason.

**Why this priority**: a person who does not know that something stayed behind cannot decide to merge it later.

**Independent Test**: merge `--track 1` of a draft that also changed track 2: left out names the track 2 change with the
reason `outside_scope`; `--track 99` and `--bars 90-95` are refused with a reason that names the missing track or bars.

**Acceptance Scenarios**:

1. **Given** a draft with changes on tracks 1 and 2, **When** the person previews or applies `--track 1`, **Then** left out
   names every changed note of track 2 (by track and bars) with `outside_scope`, never an empty list.
2. **Given** the same draft in the window with "Active track only", **When** the person prepares the merge, **Then** the
   window's status names what stays in the draft.
3. **Given** a track id or bars that neither song has, **When** the person merges with that scope, **Then** the
   merge is refused, names the track or bars that do not exist in either song, and writes nothing.

---

### User Story 3 - What the person decided stays decided (Priority: P1)

A person merges a track and answers a conflict there with "keep current". When they later merge the whole draft, that
conflict is not asked again, as long as the draft did not change that item since. If the draft changed it again, it is a
new question.

**Why this priority**: asking a settled question again invites the person to undo their own decision by mistake.

**Independent Test**: a conflict answered "keep current" in a `--track 1` merge; a full merge afterwards takes the rest and
does not ask that conflict; after the draft changes that note once more, the full merge asks it again.

**Acceptance Scenarios**:

1. **Given** a limited merge whose conflict the person answered "keep current", **When** they merge the whole draft,
   **Then** that item keeps main's value, is named as decided earlier, and is not a question.
2. **Given** the draft changed that item again after the limited merge, **When** they merge the whole draft, **Then** the
   item is a conflict again.
3. **Given** the answer was take base, take incoming or a typed value, **When** they merge the whole draft, **Then** main's
   note stays as it is then (also when main changed it after the answer) and is neither taken nor asked.
4. **Given** a merge of the whole draft with any answer, also when the draft had set a lock, **When** they merge the same
   draft again, **Then** it is refused as having nothing to merge.

---

### User Story 4 - Workspaces with an earlier limited merge get their rest back (Priority: P2)

A workspace made by an older program already has a limited merge recorded as a full merge. When the person merges that
draft again, the merge finds what the earlier merge left out, names each such item with the reason that it was left out
by an earlier limited merge, and offers to take it. Nothing old arrives silently.

**Why this priority**: songs made before the fix would keep losing the rest; but it only affects those that used a scope.

**Independent Test**: a workspace where a `--track 1` merge was recorded with the draft as full parent (made with the old
rule); a full merge names each left-out item as `earlier_partial` in the preview and the reply before the commit and takes
it on apply; the person can leave it out again in the window, and that counts as decided.

**Acceptance Scenarios**:

1. **Given** such a workspace, **When** the person previews the full merge, **Then** each item the earlier merge left out
   is listed in `earlier_partial` with the reason `left_out_by_earlier_merge` (and the version of that merge) before
   anything is written.
2. **Given** the person changed such an item on main after the earlier merge, **When** they merge, **Then** it is a
   conflict and a question, never an overwrite.
3. **Given** the three versions do not show clearly whether an item was left out or decided, **When** they merge,
   **Then** the item is named `unclear` and asked, never taken or kept by a guess.
4. **Given** the window, **When** the person leaves such an item out again, **Then** it counts as decided and is not
   offered again.

---

### User Story 5 - A draft with something left over never looks fully merged (Priority: P2)

Wherever the studio shows whether a draft is merged (branch lists, ahead and behind figures, the history view, the
promotion of a candidate, and above all deleting or archiving a draft), a draft with something left over is shown as not
fully merged, and is never offered for deletion as safe.

**Why this priority**: deleting a draft that still holds the only copy of a change loses it for good.

**Independent Test**: after a limited merge that left something out, every listed place reports the draft as not fully
merged, and deleting it asks for the same confirmation as deleting an unmerged draft.

**Acceptance Scenarios**:

1. **Given** a draft with something left over, **When** the person lists branches or reads ahead and behind, **Then** the
   draft is not reported as merged.
2. **Given** the same draft, **When** the person deletes or archives it, **Then** it is treated as unmerged (not as safe).
3. **Given** an assistant draft with something left over, **When** the person previews the cleanup of drafts, **Then**
   the draft is not offered for removal and the reason names the left-over changes.

### Edge Cases

- A part taken by a limited merge and edited or deleted on main since: main's edit stands; only a later draft change of
  that part is taken (main unchanged there) or asked (main changed it too), lead rule 2026-12-23.
- A `--track 1` merge of a draft that also changed a chord, a section energy and a setting: those are named once and a
  later whole merge brings them (reader C, 2026-12-23).
- Several limited merges in a row (track 1, then bars, then a newer version of the draft), with old and new records mixed:
  every change arrives once, none twice, none lost.
- A rest item in a locked part of main is refused as in any other merge (locks stay strict).
- A merge of the whole draft while a part of main is locked: what the lock keeps out stays in the draft and is named; as long as the
  lock stays, a further merge asks for that item alone; after unlocking it arrives, and only it. A lock that only the draft has is
  named as before and leaves nothing behind.
- A limited merge that takes nothing is still refused as taking nothing (MG-4159); a limited merge that takes everything
  is recorded as a complete merge.
- The memory of limited merges holds only version ids, item names and numbers: no notes, no text. It is never written into project files, export folders, MIDI or MusicXML, does not detach a plan and does not count as a musical change.
- A limited merge that is undone or restored away: its memory goes with the version it was written in; the memory of the
  other limited merges stays. The undo of a merge that completed the draft, and of an older program's limited merge: MG-4371.
- The song goes through a project file and comes back as an edit: the memory is not in the file and is worked out again from
  the versions (names of answered questions are then not listed as decided earlier; the answers still hold).
- A value that went back to an earlier one: a note that both sides had before is read as not changed since, as in every merge.
- Three or more branches merged into each other crosswise: where two earlier common versions disagree about an item, it is
  asked. That no change can be lost there is not shown by a test; the made-up songs of SC-009 have two branches.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge limited to tracks or bars that leaves any change of the draft behind (compared with a merge of the
  whole song from the same versions; any change the merge knows: notes, tracks, chords, section energies and other section
  changes, settings, tempo and key) MUST NOT record the draft as merged; the target's new version MUST remember which
  version of the draft it took from.
- **FR-002**: A later merge of that draft, or of a newer version of it, MUST take every change the earlier limited merge
  left out (subject to conflicts and locks as in any merge), and MUST NOT take again or ask about what was already taken.
  For the items an earlier limited merge settled (took, asked, or found equal), the base of comparison is the draft version
  at that merge: a later change or deletion of such an item on the target stands; a later draft change of it is taken when
  the target is unchanged there and asked when the target changed it too. The rest keeps the old common value. The same
  MUST hold when the target is merged into the draft, and for a merge after that. Each limited merge MUST be remembered by
  itself, and its tracks and notes by their numbers in the draft's version.
- **FR-003**: A limited merge that takes every change of the draft MUST be recorded as a complete merge, so a later merge
  of the same draft version is refused as having nothing to merge. This MUST hold for every complete merge, whatever the
  answers to its questions were and when the draft also set or cleared a lock. A merge that a lock of the target kept something out of
  is not complete (FR-010).
- **FR-004**: The preview and the reply of a limited merge, and the merge window, MUST name what stays in the draft (each
  change outside the scope by track and bars) with the reason `outside_scope`; an empty left-out list while a change
  stays behind is a fault.
- **FR-005**: A merge whose track or bars do not exist in either song MUST be refused with a reason naming them, before
  anything is written. (`--track 99` is already refused since batch Q as taking nothing; only its reason is corrected.)
- **FR-014**: The refusal of a merge that takes nothing (`ws.merge.nothing_taken`, MG-4159) MUST name the changes outside
  the scope, notes included; it MUST NOT say "it has no change for this target" while the draft has changes outside the
  scope.
- **FR-006**: Every question the person answered in a limited merge MUST be remembered as settled, whatever the answer was
  (keep current, take incoming, take base, a typed value); only version ids, item names and numbers are kept. A later merge
  MUST keep the target's value for it without asking and, unless the draft's value was taken, name it as decided earlier.
  When the draft changed the item since and the target's value is not the one the draft had then, it is a conflict again.
  A question that only had "keep current" as an answer (a locked item) is not settled and is asked again.
- **FR-007**: For a workspace whose earlier limited merge was recorded as complete, a merge of that draft MUST find the
  items that merge left out from the three versions it joined, list each in `earlier_partial` (item, reason, the merge's
  version) in the preview and the reply before writing, and take them on apply; an item the person changed on the target
  since is a conflict; an item the three versions do not settle (the merge's value is neither its first parent's nor the
  draft's, or a version cannot be read) is listed in `unclear` and asked.
- **FR-008**: In the window, an `earlier_partial` item the person leaves out again MUST count as decided (FR-006), also
  when that merge is recorded as complete. A whole track that was left behind has no row: it is taken, and the window says so.
- **FR-009**: Every place that shows or uses whether a draft is merged (branch lists, ahead/behind, history view,
  promotion, deleting and archiving a draft) MUST treat a draft with something left over as not fully merged; deleting or
  archiving it MUST NOT be offered as safe.
- **FR-010**: Locks MUST stay strict: a left-over change in a locked part of the target is refused as in any other merge. What only a
  lock of the target kept out of a merge, limited or not, MUST be named with the reason `locked`, MUST stay in the draft (FR-001,
  FR-009, FR-013), and MUST arrive with the next merge after unlocking.
- **FR-011**: Workspaces written with this rule MUST still open and merge in older versions of the program (no new
  storage format; nothing existing is rewritten).
- **FR-012**: The memory of limited merges MUST NOT appear in exported project files, export folders, MIDI or MusicXML,
  MUST NOT detach the song's plan and MUST NOT count as a musical change. Portable archives, backups and the canonical
  JSON output hold the stored versions unchanged, this memory included. The existing memory of merged versions (merge.numbers) MUST NOT detach the plan either: a
  merge that changes no music keeps an attached plan attached (lead ruling, 2026-12-23); merge.numbers stays in exported
  project files as today.
- **FR-013**: The cleanup of assistant drafts MUST never remove a draft version that still has something left over (a
  version the target took only in part, by the new record, by an older full-parent limited merge or by the acceptance of
  selected parts); it MUST name that reason (`rest_not_merged`, or `rest_unknown` when it cannot be told). Removing such a
  draft on purpose MUST name what would be lost and need a separate yes from the person, in the window and on the command
  line.
- **FR-015**: A merge of the song back into its draft MUST keep the draft's left-over changes. After a limited merge that this
  program wrote with something left behind is undone or restored away, a later merge MUST bring the parts it took as well, also
  when other limited merges of the same draft version stay. Not in this feature, and named here so that nobody relies on it:
  after the undo of a complete merge (also a limited one that took everything that was left) a later merge still says "already
  part of the branch", and after the undo of an older program's limited merge the parts it took stay out without a name. Both
  are MG-4371.
- **FR-016**: A limited merge without the memory of FR-006 (written before it, or lost through a project file) MUST be worked
  out from its stored versions and scope; when a version cannot be read, the merge MUST be named `unclear`.

### Key Entities

- **Limited merge**: a merge with a track or bar scope.
- **Rest**: the changes of a draft that a limited merge did not take (outside the scope, or left out for another reason):
  every kind the merge knows (notes, tracks, chords, sections, settings, tempo, key), not only notes and tracks.
- **Record of a limited merge**: the version of the target and of the draft at that merge, the items it settled, and which of
  them the person answered with something else than the draft's value. It belongs to the song's stored version.
- **Decided item**: an answered question that did not take the draft's value; named as decided earlier.
- **Earlier partial merge**: a limited merge recorded as complete by an older program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the repeat of research's case (two tracks, merge one, then all) 1 of 1 left-out change arrives in the
  second merge, for `--track`, `--bars` and the window; 0 changes arrive twice.
- **SC-002**: In a chain of three limited merges (track 1, bars, then a newer draft) with old and new records mixed, every
  change of the draft is in main exactly once at the end.
- **SC-003**: 0 limited merges that leave something behind reply with an empty left-out list.
- **SC-004**: A conflict answered in a limited merge is asked and taken 0 times by later merges while the draft's value is
  unchanged, for each of the 4 answers, and asked 1 time once it changed.
- **SC-005**: In an older workspace, 100% of the items its earlier limited merge left out are named `earlier_partial`
  before the commit; 0 are written without being named.
- **SC-006**: 0 places list a draft with something left over as fully merged or safe to delete.
- **SC-007**: Each acceptance test fails with its planted fault: today's parent rule, an empty name list, the
  older-workspace check switched off, a decided item asked again, and a cleanup that ignores the rest.
- **SC-008**: 0 draft versions with something left over are offered by the cleanup as removable.
- **SC-009**: For 400 made-up songs with fixed seeds, each with a random order of limited merges, undos, edits on both sides,
  merges of main into the draft and a last whole merge, 0 notes or tracks of either side are missing without being asked or
  named as left behind, 0 later changes of the target are overwritten without a question, and the finished merge is offered 0
  times again; in under a minute (the test is stopped after 60 seconds).
- **SC-010**: A song written with this rule opens and merges in the last version of the program before it (1 of 1).

## Assumptions

- "Compared with a merge of the whole song" means the same base, target and draft versions staged without the scope; a
  limited merge is complete when it takes and asks everything that the whole-song merge would.
- The partial acceptance of a candidate (MG-508) already records one parent; it writes no record of its own, so a part that the
  person set back on the target afterwards is taken again by a later whole merge and named in `taken`.
- MG-3559's list of merged numbers stays; this feature adds its own memory beside it.
- The collaborative mode merges whole songs and is unchanged.
- No owner decision is needed: the storage rule was approved by the lead (2026-12-23).
