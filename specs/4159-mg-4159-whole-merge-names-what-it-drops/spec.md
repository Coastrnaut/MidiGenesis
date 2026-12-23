# Feature Specification: A merge brings every change it can, and names every change it leaves out

**Feature Branch**: `fix/mg-4158-4159-lost-edits` (spec folder `specs/4159-mg-4159-whole-merge-names-what-it-drops`)

**Created**: 2026-12-22

**Status**: Draft

**Input**: MG-4159 (extends MG-3564, the merge window's questions, and MG-3563, the song-wide parts). Found by research
(RP-399, 2026-12-22, page `docs/lab/research-review-audit/rp397-rp399-rp679-edits-and-diff.md` on research/paper). A
merge of a whole branch takes chords and sections only when bars are given (src/workspace/merge_action.cpp:138-150; the
studio's merge window has the same rule, src/gui/merge_dialog.cpp:92-104). So a merge without bars drops a changed chord
and a changed section energy, ends with success, and names nothing as taken or left out (28 of 28 songs). With bars the
chord and the energy arrive, but a changed setting (for example the pad and bass guard) neither arrives nor is named.

## Clarifications

### Session 2026-12-22

Resolved with documented defaults (autonomous run; lead decisions, reversible):

- Q: When main and the branch changed the same setting differently, is it a question for the person or a named left-out item? → A: A named left-out item (`both_changed`), and main's value stays, like tempo and key today (MG-3563). Chords and sections changed on both sides are conflicts the person answers (AC-3).
- Q: Does the refusal for a merge that takes nothing apply to the preview as well as to the apply? → A: Yes on the command line: its preview applies to a copy, so both end with the refusal and the same report; a caller that only stages the merge (the window) sees "0 change(s) will be taken" with the left-out list.
- Q: Does a merge that takes nothing but has conflicts get the nothing-taken refusal? → A: No; conflicts keep their own refusal (`ws.merge.conflicts`), because answering them may take something.
- Q: Are intent constraints taken by a whole-song merge? → A: No change to that rule (MG-3564 keeps constraints out unless asked); a constraint the incoming branch changed is now named in left out with `outside_scope`.
- Q: Is a merge whose every conflict the person answered "keep current" a merge that takes nothing? → A: No (lead ruling 2026-12-22, after an independent reading): the answers are a decision, so the merge is written and the branch counts as merged, as the window has always done; `ws.merge.nothing_taken` is only for a merge that takes nothing when nobody chose that (for example `--bars 3-3`). The command line and the window follow the same rule (FR-005, FR-006).
- Q: Can a setting be left out as `locked` (FR-002)? → A: Only if taking it changed locked music or how it sounds. No stored setting does today (the merge's lock trial reads notes, chords, controllers and timing, not the settings), so the reason is kept as a guard and the tests check the other side: a setting is taken under a lock covering every track and bar.
- Q: Does a promotion (draft promoted into its origin) also refuse when it takes nothing? → A: No; FR-006 is for merges only. A promotion keeps its own rules, but its whole-song merge now also takes chords, sections and settings (FR-001, FR-002).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A whole-song merge brings chords, sections and settings, or names them (Priority: P1)

A person changes one chord, the energy of one section and one setting on a branch, then merges the whole branch into
main. The preview lists each of the three as taken (or as left out with the reason), and after the merge main has each
change that the preview listed as taken.

**Why this priority**: today the three changes are silently lost, and the person believes the branch is merged.

**Independent Test**: through the real `midigenesis_ws`: make the three changes on a branch, preview and apply a merge
into main, and read main afterwards.

**Acceptance Scenarios**:

1. **Given** a branch that changed one chord, **When** the person previews a merge of the whole branch, **Then** the
   preview lists the chord as taken, and after the merge main has the changed chord.
2. **Given** a branch that changed the energy of one section, **When** the person merges the whole branch, **Then** the
   section is listed as taken and main has the new energy.
3. **Given** a branch that changed a setting, **When** the person merges the whole branch, **Then** the setting is listed
   as taken and main has it; when the setting may not be taken (it would change how locked bars sound), it is listed in
   left out with that reason and main keeps its own.
4. **Given** the three changes, **When** the person compares the preview with the merge, **Then** both list the same
   items as taken and as left out.

---

### User Story 2 - A partial merge names what lies outside it (Priority: P1)

A person merges only bars 5-8, or only one track, from a branch that also changed a chord and a section elsewhere and a
setting. Everything the scope covers arrives; every change outside it is named in left out as outside the scope.

**Why this priority**: a partial merge is the person's choice, but the person must see what stayed behind.

**Independent Test**: the same branch merged with `--bars` and with `--track`, through the command line and through the
studio's merge window (offscreen).

**Acceptance Scenarios**:

1. **Given** a chord change in bars 5-8 and a section change and a setting change elsewhere, **When** the person merges
   bars 5-8, **Then** the chord is taken and the section and the setting are named in left out as outside the scope.
2. **Given** the same branch, **When** the person merges one track, **Then** the chord, the section and the setting are
   each named in left out as outside the scope.
3. **Given** the same branch, **When** the person prepares the merge in the studio's merge window as the whole song, as a
   bar range and as one track, **Then** the window lists the same taken items and names the same left-out items as the
   command line.

---

### User Story 3 - A change made on both sides is a question, not a silent choice (Priority: P2)

Main changed the same chord or the same section as the branch, differently. The merge asks which one to keep. When both
changed the same setting differently, it is named in left out as changed on both sides and main's value stays.

**Why this priority**: without it, the whole-song merge would overwrite main's own change.

**Independent Test**: change the same chord and the same section on main and on the branch; the merge reports a
conflict for each and writes nothing until it is answered.

**Acceptance Scenarios**:

1. **Given** main and the branch changed the same chord differently, **When** the person previews the merge, **Then**
   the chord is a named conflict and the merge writes nothing until it is answered.
2. **Given** both changed the same section differently, **When** the person previews, **Then** the section is a named
   conflict.
3. **Given** both changed the same setting differently, **When** the person previews, **Then** the setting is named in
   left out as changed on both sides, and main's value stays.
4. **Given** both changed the same chord and section, **When** the person answers every conflict "keep current" (on the
   command line `--answers "*=keep_current"`, in the window the default choices) and merges, **Then** the merge is
   written, main keeps its values, and the branch counts as merged; the command line and the window behave the same.

---

### User Story 4 - A merge that takes nothing says so (Priority: P2)

A person merges a branch whose changes all lie outside the chosen scope, or that has no change at all. The command says
that nothing was taken, names what was left out, writes nothing, and does not end with plain success.

**Why this priority**: today such a merge ends with success and an empty report, which reads as "merged".

**Independent Test**: merge a track scope that holds no change; the command ends with a refusal naming that nothing was
taken and listing the left-out items; main is unchanged.

**Acceptance Scenarios**:

1. **Given** a merge whose scope holds no change, **When** the person previews or applies it, **Then** it ends with a
   refusal (not exit 0) saying that nothing would be taken, the report names every left-out item, and main is unchanged.
2. **Given** a merge with only conflicts, **When** the person applies it, **Then** it is refused as today because of the
   conflicts (not as taking nothing).
3. **Given** a merge whose conflicts the person answered, all "keep current", **When** it is applied, **Then** it is
   not refused as taking nothing: the answers are the person's decision (User Story 3, scenario 4).

### Edge Cases

- A chord that the branch removed or added counts as a changed chord (taken, left out or in conflict like a change).
- A section's label, length or energy changed: the section is the item.
- Settings that the merge keeps by its own rules are not listed as settings: the engine records, preview sounds and
  region locks of each track (already their own items) and the merge's note-number memory. The plan is never merged
  and stays its own question.
- A setting removed on the branch counts as a change of that setting.
- Promoting a draft (the promote action) uses the same whole-song rules.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A merge of the whole song MUST take changed chords and sections like notes: taken when only the incoming
  branch changed them, a conflict when both changed them differently, and kept from the target when locked.
- **FR-002**: A merge of the whole song MUST take a changed setting when only the incoming branch changed it and taking
  it keeps the target's locked music and how it sounds; otherwise the setting MUST be named in left out with the reason
  (`both_changed` or `locked`).
- **FR-003**: A merge with a bar range or a track (and any merge, for intent constraints it does not take) MUST name in left out, with the reason `outside_scope`, every chord,
  section, intent constraint and setting that the incoming branch changed and that the scope does not take.
- **FR-004**: The preview and the apply MUST report the same taken and left-out items for the same merge.
- **FR-005**: The studio's merge window MUST follow the same rules for the whole song, a bar range and a track, and list
  the left-out items in its status.
- **FR-006**: A merge (not a promotion) that would take nothing, has no conflict and has no answered question MUST be
  refused with the code `ws.merge.nothing_taken`, a message naming the left-out items, a report beside the error, and
  nothing written; the command line ends with the refused exit code. A merge whose conflicts were all answered "keep
  current" is the person's decision: it is written and the branch counts as merged, on the command line and in the
  window alike (lead ruling 2026-12-22). A question whose only answer is "keep current" (the plan question, a locked
  item) offers no choice, so answering it does not make a merge that takes nothing into a decision.
- **FR-007**: Settings are the song's stored metadata entries other than those the merge keeps by its own rules (the
  engine record and preview sound of each track, the region locks, the merge's note-number memory, the plan copy and the
  project id).

### Key Entities

- **Item**: a note, track, chord (by start), section (by start bar), intent constraint (by id) or setting (by name).
- **Taken**: items the merge brings into the target.
- **Left out**: song-wide parts and items the merge does not bring, each with a reason (`outside_scope`, `both_changed`,
  `locked`, and the existing reasons of MG-3563).
- **Conflict**: an item both sides changed differently, which the person answers.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a branch with one changed chord, section energy and setting, a whole-song merge takes 3 of 3 (or names
  each one left out) and main has every taken change after the merge; 0 are silently lost.
- **SC-002**: With a bar range and with a track, 0 changed items are neither taken nor named, on the command line and in
  the window.
- **SC-003**: Changing the same chord and section on both sides gives 2 named conflicts; the same setting gives 1 left-out
  item `both_changed`.
- **SC-004**: A merge that takes nothing ends with a non-zero exit and names its left-out items; main is unchanged.
- **SC-005**: Each acceptance test fails on today's code path (the planted fault: chords and sections only with bars,
  settings never named), so the tests are shown to detect the fault.

## Assumptions

- The reason names follow MG-3563's left-out list (`outside_scope`, `both_changed`, `locked`); a setting is named
  `setting:<name>`, a chord `chord:<start tick>`, a section `section:<start bar>`, a constraint `constraint:<id>`.
- A changed setting on both sides is named in left out, as tempo and key are today (MG-3563), not asked as a conflict
  (Clarifications Q1).
- The refused exit code for a merge that takes nothing is the one `ws.restore.nothing` uses (exit 7, refused, as merge conflicts are).
- User's way: `midigenesis_ws studio branch merge` (preview with `--dry-run`, apply with `--base-revision`) and the
  studio's merge window offscreen.
