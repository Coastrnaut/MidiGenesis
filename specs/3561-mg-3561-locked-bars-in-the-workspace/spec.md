# Feature Specification: MG-3561 locked bars in the song workspace

**Feature**: MG-3561 | **Created**: 2026-12-13 | **Status**: Draft

**Input**: Lead, 2026-12-13: "a locked section keeps its tempo, metre and key in the song workspace too", with the controllers of MG-3558, and: "Where a name fits more than one section, act on none silently: ask for or accept a place, and say which ones there are; unlocking one of two must work alone."

MG-3558 made the commands that write files refuse a change that lets locked bars be heard differently. The song workspace has a rule of its own, which does not look at tempo, metre, key or at a controller set before the locked bars. This feature gives the workspace the same rule, and clears up the places that mix up two sections of one name.

"Locked bars" means the bars of a locked section and the bars of a region lock. "Heard differently" means what MG-3558 says: another tempo, metre or key in force in these bars, or a track that sounds there and enters them with another controller value, bend or instrument.

## Clarifications

### Session 2026-12-13

The lead named five points to settle. Answered from the code and the lead's order, without asking further:

- Q: Is a merge an old state or a new change? → A: A new change. Only undo, redo and restore go back to a state the person already had.
- Q: Is a whole merge refused because of one such change? → A (lead): No. Where the change is an item of its own, the item is a conflict with "keep current" as the only answer, as for other locked items, and the rest merges. The whole merge is refused only where that isn't possible, and the text names the bars.
- Q: Which items can that be today? → A: Only a track with other controllers, bends or instrument. A merge never brings over tempo, metre or key: the result keeps those of the version it lands on.
- Q: Does the text of a refusal that exists today change? → A: No. A change of locked notes, chords or events is refused with the words it has now. The new words come only where today nothing is said.
- Q: What does a compiled plan in the workspace do with controllers? → A: It keeps none, as in the commands, so its refusal has the words of MG-3558 for that.
- Q: How is "unlock one of two" stored, when the stored list of locks holds names only? → A: The stored list keeps its form, so stored fingerprints stay. Which of the two changed is read from the two versions: same name, same first bar, same length.
- Q: Does importing an old project count as a new change? → A: The first version of an import has no locked bars before it, so nothing can be refused.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A new change can't alter how locked bars are heard (Priority: P1)

A person has locked the Chorus in a song workspace. Whatever is stored afterwards as a new change, by the person, an AI role, a merge or a script, the Chorus is heard as before.

**Why this priority**: a lock that holds the notes but lets the key or tempo change under them breaks its promise.

**Independent Test**: lock a section, store a key change before it, look for the refusal and the unchanged version.

**Acceptance Scenarios**:

1. **Given** a song with Chorus (bars 5-8) locked, **When** a key change at bar 3 that still holds in bar 5 is stored, **Then** it is refused, the text names the Chorus, bars 5-8, the key and bar 5, and the song keeps its version.
2. **Given** the same song, **When** a key change at bar 3 comes with the old key again at bar 5, **Then** it is stored.
3. **Given** the same song, **When** an AI role proposes another tempo in bar 6, **Then** it is refused before a proposal or draft branch is stored.
3a. **Given** the same song and another branch in which the Lead has a new volume at bar 1 and new notes in bar 12, **When** that branch is merged, **Then** the notes come over, and the track's settings are shown as locked with "keep current" as the only answer.
4. **Given** the same song, **When** the tempo changes only from bar 9 on, **Then** it is stored.

---

### User Story 2 - The person can always go back, and can always change their mind (Priority: P1)

Undo, redo and going back to an earlier version bring back a state the person already had. They are never refused by this rule. A person who wants the change unlocks, changes and locks again.

**Why this priority**: without it an old project could lock the person out of their own history.

**Independent Test**: in a project that already holds a key change under a locked section, undo, redo and restore across it.

**Acceptance Scenarios**:

1. **Given** a project from before this feature in which a key change under a locked section is stored, **When** it is opened, **Then** it opens with the same versions.
2. **Given** that project, **When** the person undoes, redoes or restores across that change, **Then** each works.
3. **Given** a locked Chorus, **When** the person unlocks it, changes the key and locks it again, **Then** each of the three steps is stored, and the refusal text had named these steps.
4. **Given** a locked Chorus, **When** one step unlocks it and changes its key together, **Then** it is refused with the words "unlock first, then edit".

---

### User Story 3 - Two sections with one name are told apart (Priority: P2)

A song has two sections called "Chorus". Locking, unlocking, showing and guarding act on the one that is meant.

**Why this priority**: the wrong part gets locked or stays open without a word. It needs a song with repeated names, so it is rarer than story 1.

**Independent Test**: two sections "Chorus" at bars 5 and 17, both locked; unlock the second alone.

**Acceptance Scenarios**:

1. **Given** Chorus at bar 5 and at bar 17, **When** the person asks to lock "Chorus" by name alone, **Then** nothing changes and the text lists "Chorus, bar 5" and "Chorus, bar 17" and says how to name one.
2. **Given** the same song, **When** the person names "Chorus, bar 17", **Then** only that one is locked.
3. **Given** both locked, **When** the second is unlocked, **Then** that is stored and the first stays locked and protected.
4. **Given** only the second locked, **When** the plan outline is shown, **Then** only the second is marked as locked and both show their bar.
5. **Given** `evolve.refine` is asked to guard "Chorus" in this song, **When** no place is given, **Then** it is refused before any search and lists the two; with a place it guards that one.

### Edge Cases

- One section has the name: the name alone is enough, as today.
- A section's name itself ends in ", bar 17": an exact name that fits one section wins over the reading as a place.
- The place given fits none of the sections of that name: refused, with the places that exist.
- Two sections with one name at the same bar: they can't be told apart; refused, with the advice to rename one.
- Region locks that can't be read: nothing new may be stored that changes how any bar is heard, as MG-3558 decides.
- A change that also unlocks other material by going back (undo, redo, restore): not refused by this rule.
- A controller in front of the locked bars on a track that is silent in them: stored.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The workspace MUST refuse every new change after which locked bars of the version it builds on are heard differently. New changes are: an edit by a person, a compiled plan, a proposal of a role, an approval, a change of constraints and a lock change, on every branch.
- **FR-001a**: In a merge, an incoming track whose controllers, bends or instrument would let locked bars be heard differently MUST be a conflict with the reason "locked" and "keep current" as the only answer, and everything else MUST merge. When the merged song as a whole would still let locked bars be heard differently, the merge MUST be refused and the text MUST name the bars.
- **FR-002**: The refusal MUST come before a version, proposal, candidate or draft branch is stored, also where a place checks locks ahead of the workspace: role results, proposals and candidates, plain and resolved merges, workbench drafts, templates and AI tools with a song workspace. Recorded takes and repairs change notes only, so their present check is enough.
- **FR-003**: Undo, redo and restore MUST NOT be refused by this rule. Opening, checking and exporting a stored project MUST NOT apply it.
- **FR-004**: The text of a refusal MUST name the lock, its bars, what would be heard differently and from which bar, and what can be done: unlock it, change and lock again (this is three steps); or give the old value back where the locked bars begin, when the change begins before them. Where the one who reads it can't unlock (a role or an AI tool), the words "leave it out of the change" MUST be there as well.
- **FR-004a**: A refusal that exists today MUST keep its words and its code.
- **FR-005**: The rule, its bars and its words MUST come from one shared function, used by the workspace and by the commands of MG-3558. What is in force at a bar (key, tempo, metre, controller) MUST mean the same for a change on the harmony lane that begins before the locked bars.
- **FR-006**: A lock change MUST stay free of content: when it unlocks bars and lets them be heard differently in one step, it MUST be refused with "unlock first, then edit".
- **FR-007**: Where a section is named to lock, unlock or guard it and the name fits several, nothing MUST be changed, and the refusal MUST list each one as "NAME, bar N". The form "NAME, bar N" MUST be accepted there. Bars in this form count from 1. This holds for the lock edit of roles and the orchestrator, `studio lock add` and `studio lock remove` with `--section`, and the guarded sections of `evolve.refine`.
- **FR-008**: A person MUST be able to unlock one of two locked sections of one name; the other MUST stay locked and protected.
- **FR-009**: The plan outline MUST mark as locked only the sections that are, and MUST show the bar of sections that share a name.
- **FR-010**: A song without locks MUST give the same versions and content fingerprints as before, and stored fingerprints of locks MUST NOT change.

### Key Entities

- **Locked bars**: the bars of a locked section or a region lock of the version a change builds on.
- **Place of a section**: its name and its first bar, counted from 1, written "Chorus, bar 17".

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For each kind of new change of FR-001, one planted key change under locked bars is refused and leaves the version, the proposals and the branches as they were.
- **SC-002**: For undo, redo and restore, one such change that is already stored can be crossed in both directions.
- **SC-003**: Ten projects without locks get the same versions and fingerprints from the program before and after this feature, compared by hand.
- **SC-003a**: A merge with one such track and ten other changes brings over the ten.
- **SC-004**: For each place of FR-007 to FR-009, a song with two sections of one name is handled without acting on the wrong one.

## Tests whose expectation changes

None found by reading. Searched were the tests that lock a section or a region (40 files). Those that then change tempo, metre, key or controllers either do it outside the locked bars (`section_lock_notes_check`, `region_locks_check`: an event at the first tick after them), call the older rule directly, which stays as it is, or expect a refusal already. Not proven by a run.

## Finding, not changed here

A merge leaves out tempo, metre and key changes of the incoming branch and doesn't say so. With locked bars this is safe; without them a person may miss the change.

## Assumptions

- The program offers the way out in words. It does not trim a change by itself: leaving bars out silently would store something the person did not ask for. Accepting a proposal for chosen bars only exists already and passes when the old value is given back.
- A merge is a new change: it brings together two states the person never had together.
- In a merge a track's name, instrument, volume setting and controllers are one item, so "keep current" keeps all of them.
- Places that use a section name without a lock or a guard (a section to evaluate, a clip by section, a theme in a section, the list of changed sections) stay as listed in MG-3558.
- The settings of a track that isn't locked (its instrument, volume or pan setting as a whole) stay outside, as in MG-3558.
- Limits of MG-3558 hold here too: values are compared per track, not per shared MIDI channel, and a note that only rings through a held pedal counts as silent.

## Tests per requirement (T021)

All were written before they were run (BUILD-1000); all run and pass on 2026-12-18 (tasks.md, "Converge (2026-12-18)").

| Requirement | First half | Test | Second half and its test |
|---|---|---|---|
| FR-001 | refused for every kind of new change | `locked_bars_workspace_check` changes() | a song without locks is not refused: `locked_bars_workspace_check` changes() allowed cases |
| FR-001a | the track is one "locked" question with keep-current only, the rest merges | `locked_bars_workspace_check` merges() SC-003a block | a whole merge still heard otherwise is refused, naming the bars: `locked_bars_workspace_check` merges() key and resolveConflicts cases |
| FR-002 | refused before anything is stored | `locked_bars_workspace_check` changes() and merges(): state() equal before and after | the places ahead of the workspace: test_orch_state (roles), `locked_bars_workspace_check` (saveCandidate, applyManualEdit, resolveConflicts); templates, song tools and result ingestion: none new, read only |
| FR-003 | undo, redo and restore are not refused | `locked_bars_workspace_check` goingBack() | opening a stored project is not refused: `locked_bars_workspace_check` goingBack() reopen |
| FR-004 | the words of the refusal and the advice | `locked_bars_workspace_check` changes() texts | the "leave it out of the change" part for roles: test_orch_state |
| FR-004a | old refusals keep their words | existing lock tests, unchanged (none edited) | old codes kept: `locked_bars_workspace_check` changes() code checks |
| FR-005 | one shared function | `lock_check` (MG-3558) and `locked_bars_workspace_check` keys() | the harmony lane before the bars: `locked_bars_workspace_check` changes() key at the bar before |
| FR-006 | a lock change holds no content | `locked_bars_workspace_check` goingBack() unlock plus key in one step | a plain unlock passes: `locked_bars_workspace_check` goingBack() |
| FR-007 | two of one name: nothing changed and both listed | `section_place_check`, test_orch_state "VERSE, bar 2", studio_edit_core_check TwoChoruses, test_mcp_evolution | "NAME, bar N" accepted: the same tests, the hit cases |
| FR-008 | unlock one of two | `locked_bars_workspace_check` twoOfOneName() | the other stays protected: `locked_bars_workspace_check` twoOfOneName() |
| FR-009 | the outline marks only the locked one | test_composer_workbench outlineTellsSectionsOfOneNameApart | the bar is shown for shared names: the same slot |
| FR-010 | songs without locks unchanged | T020: `lockfree_versions_check --list`, equal before (27e208a51) and after (2026-12-18) | stored lock fingerprints unchanged: none new; the stored list keeps names only (`locked_bars_workspace_check` twoOfOneName()) |
