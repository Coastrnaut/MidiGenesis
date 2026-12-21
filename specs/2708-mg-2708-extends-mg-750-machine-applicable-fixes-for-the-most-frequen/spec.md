# Feature Specification: Preview a fix before it is applied, and name what a repair must keep (MG-2708)

**Feature Branch**: `feat/g-critique-4` (spec dir `specs/2708-mg-2708-extends-mg-750-machine-applicable-fixes-for-the-most-frequen`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger acceptance (what is left after MG-750): "AC-1: AC1 preview against a selected passage, before/after render, metre and
locked-phrase preservation; AC2 typed localized hard/soft counterexamples in repair turns. AC-2: Fix safety, backwards-compatible
errors, corpus migration and formatter shrink require separate checks."

## Context and evidence

- MG-750 offers a fix with an MGL problem and MG-1397 applies it in the plan editor. Neither shows what the fix does to the music. The
  person learns it after the fix is applied.
- MG-1964 gave the planner's repair turn a list of failed checks, each marked hard or soft, with its code and place. The list has no
  type and does not say which parts of the plan are right and must stay. The offline repair turn (`studio mgl repair`) sends only the
  first problem, without hard or soft.
- The safety of the fixes, the unchanged old errors, the song corpus and the shrinking of a formatter fault are proved today inside
  larger tests of MG-750, MG-756 and MG-734. The review asks for four checks that can fail one at a time.

## Clarifications

### Session 2026-12-21

Resolved autonomously (owner rule: routine, reversible decisions use documented defaults).

- Q: With what is the metre compared when the plan before the fix does not parse? → A: With the song, when one is given. Without a song
  the metre before is "not known"; that alone does not make a fix unsafe, and the preview says it.
- Q: Which song is "before" in the plan editor? → A: The open song, because Apply compiles over it.
- Q: Does a compile that needs a lock report locked music as kept? → A: Only when the lock check that guards saving passes on the two songs. The
  preview uses that same check, so preview and save cannot disagree.
- Q: Are counterexamples sent to a real model by default? → A: No. The option is off; a new default needs a paid comparison first.
- Q: What does "changed" mean for a kept statement? → A: Its text differs after both plans are written in the canonical form when they parse,
  else after leading and trailing blanks are removed.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See what a fix does before applying it (Priority: P1)

A person chooses a problem that offers a fix and asks for a preview, for the whole song or for some bars. The preview shows the changed
lines before and after, the notes of those bars before and after, whether the metre stays as it was and whether locked music stays. The
plan and the song are not changed.

**Why this priority**: it is the first half of the acceptance, and a wrong fix is cheapest to see before it is applied.

**Independent Test**: `mgl.fix_preview` and `cli.mgl_fix_preview`.

**Acceptance Scenarios**:

1. **Given** a plan with a misspelt engine name, **When** its fix is previewed, **Then** the one changed line is shown before and after,
   the notes after the fix are listed, and the plan file has the same bytes as before.
2. **Given** a song that already has notes and a selected passage of bars, **When** a fix is previewed over that song, **Then** the notes of the
   passage are listed before (from the song) and after (from the corrected plan), and the number of changes outside the passage is
   given.
3. **Given** a fix that would change the metre, **When** it is previewed, **Then** the preview says "metre changed" with both metres and
   the fix is marked as not safe.
4. **Given** a song with a locked phrase that the corrected plan would change, **When** the fix is previewed, **Then** the preview names the
   lock and the fix is marked as not safe; **When** the locked phrase stays, **Then** the preview says that locked music is kept.
5. **Given** the plan editor with a chosen problem that offers a fix, **When** the person presses "Preview fix", **Then** the preview is
   shown in the editor's preview area, the plan text is unchanged and Undo has nothing new.

---

### User Story 2 - A repair turn says what is wrong and what must stay (Priority: P1)

A repair turn gets a list of counterexamples. Each has a type, a place, what was found, what is required and whether it is hard or
soft. The turn also lists the statements that are right and must be kept.

**Why this priority**: it is the second half of the acceptance.

**Independent Test**: `mgl.repair_counterexamples` and `cli.studio_mgl_repair_counterexamples`.

**Acceptance Scenarios**:

1. **Given** a plan with one error and one warning, **When** the counterexamples are made, **Then** the error is hard and the warning is
   soft, each has a type, a line and column, the enclosing statement and what is required.
2. **Given** the same plan, **When** the list of statements to keep is made, **Then** it holds every top-level statement except those that
   hold a hard counterexample.
3. **Given** the offline repair turn with `--counterexamples`, **When** it runs, **Then** what is sent holds the counterexamples; **When** it runs
   without the option, **Then** its output has the same bytes as before this feature.
4. **Given** the planner's repair turn with the option on, **When** a plan was rejected, **Then** the turn ends with the counterexamples and the
   statements to keep; **When** the option is off, **Then** the request has the same bytes as before.
5. **Given** a repaired plan, **When** it is compared with the rejected one, **Then** every statement of the keep list that was changed or
   removed is named.

---

### User Story 3 - Four checks that fail one at a time (Priority: P2)

**Why this priority**: it proves properties that exist; it adds no behaviour.

**Independent Test**: `mgl.fix_safety`, `mgl.fix_old_errors_unchanged`, `mgl.fix_corpus_unharmed`, `mgl.fix_formatter_shrink`.

**Acceptance Scenarios**:

1. **Given** every seeded plan of every fixable code, **When** the offered fix is applied, **Then** the problem is gone and no new error
   appears; **Given** a planted fix that brings a new error, **Then** the check names it.
2. **Given** every seeded plan, **When** it is checked, **Then** the code, message, hint and place of every problem equal those without fixes;
   **Given** a planted changed message, **Then** the check names it.
3. **Given** every song and exercise of the MGL corpus, in text and in the JSON form of the current and the older language version, **When** it is
   checked, **Then** it has no error and no fix is offered; **Given** a planted corpus plan with a fixable error, **Then** the check names it.
4. **Given** a corrected plan and a planted formatter fault, **When** the failure is shrunk, **Then** the result still fails and is smaller;
   **Given** the product's formatter, **Then** every corrected plan formats to the same meaning.

### Edge Cases

- The problem offers no fix: the preview is refused with `mgl.fix.none` and nothing is shown as a change.
- The problem number does not exist: refused with the range of numbers that exist.
- The corrected plan still has other errors: the changed lines are shown, the remaining problems are listed, no notes "after" are
  listed and the preview says so.
- The plan before the fix cannot be played and no song is given: the preview says that there is nothing to compare with.
- A passage outside the song, or one that ends before it starts: refused with the number of bars.
- A fix in the JSON form: the change is shown as the pointer with the old and the new value.
- More than 200 notes in one list: the first 200 are listed and the number left out is given.
- A plan with more than 20 problems: at most 20 hard and 20 soft counterexamples are listed and the number left out is given.
- A plan that does not parse: the statements are still found by their first word, and the keep list says that they were not checked.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `midigenesis mgl fix-preview PLAN` MUST show, for one problem of the plan (`--problem N`, counted from 1, default the first
  that offers a fix): the reason for the fix, the changed lines before and after, the problems that are left, the metre before and after,
  the state of locked music and the notes before and after.
- **FR-002**: `--bars A..B` MUST limit the lists of notes to notes that start in these bars and give the number of added and removed notes
  outside them. Without it the passage is the whole song.
- **FR-003**: The notes "before" MUST come from the song given with `--base`, else from the plan as it is when it can be played, else be
  reported as not available. The notes "after" come from the corrected plan, compiled with the same seed (`--seed`, default 1) and over the
  same song, so that its locks are respected.
- **FR-004**: The preview MUST mark a fix as safe only when the problem is gone, no new error appears, the metre is not changed (a metre before
  that is not known is reported and is no reason against the fix) and
  everything locked in the song stays. Every reason against it is listed with a code: `mgl.fix.problem_remains`, `mgl.fix.new_error`,
  `mgl.fix.metre_changed`, `mgl.fix.locked_changed`.
- **FR-005**: The preview MUST NOT change the plan, the song or any file. `--json` gives the same content as a record with the schema name
  `mg.mgl.fix_preview/1`.
- **FR-006**: The command MUST end with 0 when the fix is safe, 5 when it is not or none is offered, 2 for a wrong option and 3 for a file that
  cannot be read.
- **FR-007**: The plan editor MUST offer "Preview fix" beside "Apply fix", enabled under the same condition. It shows the same text as the
  command, over the open song, for the bars of the section whose line holds the caret, else for the whole song. It can be used with the
  keyboard and has a spoken name.
- **FR-008**: A counterexample MUST have: type (the stage at which the check failed: one of the stages of the diagnostic registry, or `lint` or
  `rule`), hard or soft, code, line and column when known, the enclosing statement when known, what was found and what is required.
- **FR-009**: Errors MUST be hard; warnings, lint findings and advisories MUST be soft. Notes are left out. At most 20 of each are listed.
- **FR-010**: The keep list MUST name every top-level statement by its first words, except the statements that hold a hard counterexample.
- **FR-011**: `studio mgl repair --counterexamples` MUST add the counterexamples and the keep list (schema name
  `mg.mgl.counterexamples/1`) to what is sent and to the result, and name the kept statements that the repair changed. Without the option
  its output MUST be byte-identical to the output before this feature.
- **FR-012**: The planner's repair turn MUST accept the same block as an option that is off by default. Off, every request MUST be
  byte-identical to the request before this feature.
- **FR-013**: The four checks of User Story 3 MUST be four separate tests, each with a planted fault.
- **FR-014**: Nothing MUST be sent over the network and no repair MUST be sent again by itself. All tests use scripted answers.

### Key Entities

- **Fix preview**: problem, fix, changed lines, problems left, metre before and after, lock state, notes before and after, changes outside
  the passage, safe or not with reasons.
- **Counterexample**: type, hard or soft, code, place, statement, found, required.
- **Keep list**: the statements a repair must leave as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For every fixable code (at least 12), the preview of a seeded plan shows the change and changes 0 bytes of the plan.
- **SC-002**: 2 of 2 planted unsafe fixes (metre, locked phrase) are marked as not safe with the right code.
- **SC-003**: 100% of the errors and warnings of the test plans appear as counterexamples with the right hard or soft mark and place.
- **SC-004**: With both options off, 0 bytes of the repair command's output and of the planner's requests change.
- **SC-005**: 4 of 4 planted faults of User Story 3 are reported, each by its own test only.

## Assumptions

- "Before/after render" means the notes, as text. Sound is out of scope: the program that plays or renders a song exists already and can be
  used on the result.
- The preview compiles once or twice per request; there is no background preview while typing.
- Out of scope: new fixes, applying several fixes at once, and any claim that counterexamples help a real model (that needs a paid
  comparison).
