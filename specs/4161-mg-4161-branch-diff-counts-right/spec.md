# Feature Specification: Branch diff counts right

**Feature Branch**: `fix/part-edit-faults`

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4161 (research RP-399, 2026-12-22; evidence `docs/lab/research-review-audit/rp397-rp399-rp679-edits-and-diff.md`
on research/paper). Acceptance: "AC-1: equal notes with new numbers count as unchanged [planted: comparison by number] |
AC-2: a changed release velocity and a changed setting are named (with MG-3955) | AC-3: the counts agree with what a
merge takes".

Faults confirmed by reading the code (not cured by batch P):
- The version comparison matches notes only by their number, so a note that is the same in every way but has a new
  number is counted as one removed and one added.
- A note's release velocity and the song settings stored with the song (for example the pad and bass guard) are not
  compared, so such a change shows only as "Plan changed" or not at all.
- A whole-song merge left chords and sections out of its scope and named nothing; only a bar-range merge looked at
  them, and song settings were never looked at.

Smallest testable readings: AC-1 = a removed note and an added note with the same track, start, length, pitch,
loudness, release velocity, articulation and motif are one "renumbered" note, not a removal and an addition. AC-2 =
the note change lists `release_velocity` (0 and 64 are the same, as MG-3955 AC-4) and the song changes list
`setting:<name>` for every stored song setting that differs (FR-003), such as `pad_bass_guard`. AC-3 = for a whole-song merge
of a branch into an unchanged target, every change the diff counts is either taken by the merge or named as left out:
notes taken = added + removed + changed + moved + 2 x renumbered; each changed chord and section is taken or left out as
`chord:<tick>` / `section:<bar>` (`outside_scope`); each changed setting is taken (`setting:<name>`) or left out.

## Clarifications

### Session 2026-12-22

Decided with documented defaults under the standing rule for autonomous work (no owner question).

- Q: Does the renumbered pair still appear anywhere in the diff? → A: Yes: as `renumbered` (old number -> new number),
  counted in `notes_renumbered` and in the summary text; never silently dropped.
- Q: Which entries stored with the song count as settings? → A: Only `pad_bass_guard` and `pad_bass_one_note_riff` (what
  later steps read as the person's choice); other entries are bookkeeping and are not listed.
  Amended after the merge of MG-4159 (2026-12-22): every stored entry except the ones the merge keeps by their own rules
  (engine records, preview sounds, region locks, merge numbers, the plan copy, the project id), so the diff and the merge
  name the same settings.
- Q: Does the merge change which note numbers it keeps for a renumbered note? → A: No: it takes the removal and the
  addition as before (two note items), so the merged song and its numbers are as before; the agreement is stated as
  2 x renumbered.

### Session 2026-12-26

Requirements review of 2026-12-25; answers are the recommended options, taken autonomously under the owner's standing
rule (decision 449) as reversible decisions.

- Q: Does a whole-song merge take chords and sections, or leave them out? → A: It takes them, like notes (MG-4159,
  merged in; FR-004, SC-002, as built and tested by core.mg4161.branch_diff). Only a merge whose bars or tracks do not
  cover a chord or section leaves it out as `outside_scope`; User Story 3 scenario 1 said the opposite and is corrected.
- Q: Which stored entries count as song settings? → A: FR-003's rule everywhere: every value stored with the song
  except the entries the merge keeps by their own rules (engine records, preview sounds, region locks, merge numbers,
  the plan copy, the project id); `pad_bass_guard` and `pad_bass_one_note_riff` are examples, not the list (Input, Key
  Entities, Edge Cases).
- Q: May the specification name commits, source files and lines, owning agents or standard-library behaviour? → A: No;
  it names product-facing names only (commands, report fields, setting names, test names) (Input, Assumptions).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The diff does not count renumbered notes as changes (Priority: P1)

A musician compares two versions where one note got a new number but sounds the same. The diff says nothing was added or
removed, and lists one renumbered note.

**Why this priority**: today the diff reports a removal and an addition for a note that did not change.

**Independent Test**: `studio branch diff` on a planted pair: `notes_added` 0, `notes_removed` 0, `notes_renumbered` 1.

**Acceptance Scenarios**:

1. **Given** a note renumbered with equal content, **When** diffed, **Then** added 0, removed 0, renumbered 1.
2. **Given** a renumbered note whose pitch also changed, **When** diffed, **Then** it stays one removed and one added.
3. **Given** identical versions, **When** diffed, **Then** the diff is empty (as before).

---

### User Story 2 - A changed release velocity and a changed setting are named (Priority: P1)

**Why this priority**: today these changes are hidden.

**Independent Test**: the same pair also changes one note's release velocity and removes the pad and bass guard: the
note shows as changed with `release_velocity`, and `song` lists `setting:pad_bass_guard`.

**Acceptance Scenarios**:

1. **Given** a release velocity 0 -> 90, **When** diffed, **Then** one changed note naming `release_velocity`.
2. **Given** a release velocity 0 -> 64, **When** diffed, **Then** no change (0 means 64).
3. **Given** the guard removed, **When** diffed, **Then** `setting:pad_bass_guard` is listed.

---

### User Story 3 - The merge takes or names what the diff counts (Priority: P2)

A musician merges a branch into a target that did not change. The merge report takes each change the diff counts or
names it as left out; nothing is dropped without a word.

**Independent Test**: `studio branch merge --dry-run` on the same pair: the counts agree as in the readings above.

**Acceptance Scenarios**:

1. **Given** one changed chord and one changed section energy, **When** merged whole-song, **Then** the merge takes
   `chord:<tick>` and `section:<bar>` and `left_out` names neither.
2. **Given** the guard removed only on the branch, **When** merged whole-song, **Then** `setting:pad_bass_guard` is taken.
3. **Given** a bar-range merge covering the chord, **When** merged, **Then** the chord is taken (as before).
4. **Given** a merge of bars 1-4 and a changed section starting at bar 5, **When** merged, **Then** `left_out` names
   `section:<bar>` with `outside_scope`.

### Edge Cases

- Several equal notes on one place: each removed note pairs with at most one added note, in note-number order.
- A setting changed on both sides differently: left out as `both_changed`.
- A setting in a track-scoped or bar-range merge: left out as `outside_scope`.
- Entries the merge keeps by their own rules (engine records, preview sounds, region locks, merge numbers, the plan copy,
  the project id) are not settings and are not listed (FR-003).
- No provider, no network; the diff and a dry run write nothing.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The version comparison MUST pair a removed note with an added note of equal content and report it as
  renumbered, not as removed and added; `studio branch diff` MUST print `notes_renumbered`.
- **FR-002**: A note change MUST list `release_velocity` when the release velocities differ (0 counts as 64).
- **FR-003**: The song changes MUST list `setting:<name>` for every stored song setting that differs (the pad and bass
  guard and its named roles among them), by the merge's rule: entries kept by their own rules (engine records, preview
  sounds, region locks, merge numbers, the plan copy, the project id) are not settings.
- **FR-004**: A merge MUST name each chord and section change it leaves outside its scope (`outside_scope`); a whole-song
  merge takes them like notes (MG-4159, merged into this branch, owns the merge side).
- **FR-005**: A whole-song merge MUST take a setting only the other version changed; otherwise name it as left out.
- **FR-006**: Identical versions MUST still give an empty diff; a diff whose only difference is renumbered notes is not
  empty (it lists them, with 0 notes added, removed, changed or moved); merges with no such changes MUST give the same report.

### Key Entities

- **Renumbered note**: a pair (old number, new number) with equal content.
- **Song setting**: a value stored with the song, other than the entries the merge keeps by their own rules (FR-003);
  for example the pad and bass guard and its named roles.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted pair (one note renumbered with equal content, one renumbered and repitched, one release
  velocity changed) the diff counts 1 added, 1 removed, 1 renumbered, 1 changed note (release velocity), 1 chord,
  1 section and the setting.
- **SC-002**: The whole-song merge dry run takes 5 note items (1 + 1 + 1 + 2 x 1), the setting, the chord and the section;
  a merge of bars 1-4 takes the chord and names the section of bar 5 as left out.
- **SC-003**: The existing branch, diff and merge tests pass unchanged.

## Assumptions

- Found on the Mac (lead, 2026-12-22): on macOS and Linux the comparison and the promotion preview could empty the
  list of changed fields of a kept change; this is fixed. Windows never showed it, so the Windows runs of
  core.workspace_version_diff_standalone, backlog.r8_208.ac01 and core.mg4161.branch_diff pass with and without the fix,
  and only the macOS and Linux runs can catch it.
- The window's merge preview text is outside this id; the report the window reads gains the left-out entries.
- A whole-song merge takes chords and sections through MG-4159, merged into this branch.
- MG-3955 (pending) adds the same field name; this id uses its name and its 0-equals-64 rule.
