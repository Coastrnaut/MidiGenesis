# Feature Specification: Critique report, musician: present (continued) (MG-2243)

**Feature Branch**: `feat/g-critique-5`

**Created**: 2026-12-21

**Status**: Draft

**Input**: Ledger MG-2243 (source CAP-0602, started under owner decision 323): "AC-1: show finding severity support:
severity and support both shown. AC-2: show metric against soft reference citation: value shown against soft reference
with citation and not-quality label. AC-3: suggest machine fix ... duplicate names and channel overflow fixable in-app.
AC-4: badge critique claim checked against score (rule-8 extension of passed MG-731): false claim badged contradicts
score; uncheckable remark not checked. AC-5: show whole song finding without bar jump (rule-8 extension of passed
MG-272): finding shown as whole song and view stays."

## Clarifications

### Session 2026-12-21

Answered by the agent with the recommended option under the owner's standing rule for routine, reversible choices.

- Q: How is the confidence written in the support statement? → A: With up to three significant digits, as the severity is written (0.82, 0.8), so both numbers read alike.
- Q: Where does the Support column go in the findings table? → A: Right after Severity, so the two are read together; the panel test is updated for the shifted columns.
- Q: Is a stated finding (the result's own statement, no measured bars) whole-song? → A: Only when it meets the same rule (cites no notes and its bars cover the song); its recorded bars are used as they are, nothing is assumed.

## Scope of this feature

Each ask is either built here or proved by a named test of a passed feature:

| Ask | Status before this feature | Work here |
|-----|----------------------------|-----------|
| AC-1 severity and support | The role findings view (MG-472) shows severity only | Built: a support statement per finding |
| AC-2 value against a soft reference | Met by MG-661: the genre review lists every human-referenced band of the song's style with the measured value against the band, the cited source and the label "soft reference, not quality" | Proved by named tests; no new output |
| AC-3 duplicate names and channel overflow fixable | Duplicate names have a fix (MG-750 fix list); channel overflow (`mgl.arr.too_many_tracks`) has none | Built: a fix for channel overflow |
| AC-4 claim checked against the score | Met by MG-747: a false claim is marked `[contradicted: ...]`, an uncheckable remark is labelled `not_checkable` and is not marked | Proved by named tests; no new output |
| AC-5 whole-song finding without a bar jump | Every finding jumps to its bars when chosen | Built: whole-song findings say so and keep the view |

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See how well a finding is supported (Priority: P1)

A musician opens the role findings of a session. Next to each finding's severity they see its support: the confidence the
critic recorded for it and how many of the notes it cites are still in the song (for example "confidence 0.82; 3 of 4
cited notes present"). A finding with nothing recorded says "support not recorded". The text view of all findings carries
the same statement.

**Why this priority**: Severity alone invites over-trust; support says how much the finding rests on.

**Independent Test**: Record a critic report with one finding of confidence 0.8 citing four notes, delete one note, open
the view: the finding shows its severity and "confidence 0.8; 3 of 4 cited notes present"; a stated finding without
confidence shows "support not recorded". A planted view that drops the support statement is rejected by the test.

**Acceptance Scenarios**:

1. **Given** a finding with recorded confidence and cited notes, **When** the view is built, **Then** its row shows the severity and the support statement, and the text line contains both.
2. **Given** a finding with no confidence and no cited notes, **When** the view is built, **Then** the support reads "support not recorded" and no number is invented.
3. **Given** a finding whose cited notes are all deleted, **When** the view is built, **Then** the support reads "0 of N cited notes present".

### User Story 2 - Repair a channel overflow in the editor (Priority: P2)

A musician's plan has more melodic tracks without a channel than MIDI has free channels. The plan check reports
`mgl.arr.too_many_tracks`. In the MGL editor the diagnostic now offers a fix: write `CHANNELS REPEAT` on its own line above
the first track, which the hint already names, so the plan is accepted for a file a DAW plays. Duplicate names keep their
existing fix.

**Why this priority**: A refusal with no repair path stops the musician.

**Independent Test**: A plan with 16 melodic tracks without CHANNEL gets the fix; applied, the plan has no
`mgl.arr.too_many_tracks` and no new error; a plan that already says `CHANNELS REPEAT` gets no such fix.

**Acceptance Scenarios**:

1. **Given** a plan refused with `mgl.arr.too_many_tracks`, **When** fixes are computed, **Then** one fix inserts `CHANNELS REPEAT` on a new line right before the first TRACK statement and nothing else changes.
2. **Given** the fixed text, **When** it is checked again, **Then** the overflow diagnostic is gone and no new error appears.
3. **Given** a duplicate section name, **When** fixes are computed, **Then** the existing duplicate-name fix is still offered.

### User Story 3 - A whole-song finding keeps the view (Priority: P2)

A finding about the whole song (it covers every bar of the song and cites no notes) is shown as "whole song" in the Where
column. Pressing Enter on it does not move the piano roll; the status says the finding is about the whole song and the view
stays where it is.

**Why this priority**: A jump to bar 1 for a song-wide finding loses the musician's place for no reason.

**Independent Test**: A song of 8 bars with a track finding over bars 1-8 and no notes: Where reads "<track>, whole song";
Enter emits no navigation and the status says the view stays. A bar finding at bar 6 still navigates.

**Acceptance Scenarios**:

1. **Given** a whole-song finding, **When** the view is shown, **Then** its Where text reads "whole song" (with its track when it has one) instead of a bar range.
2. **Given** that finding is current, **When** Enter is pressed, **Then** no navigation request is made and the status reads that the finding is about the whole song and the view stays.
3. **Given** a finding of bars 6-6, **When** Enter is pressed, **Then** it navigates as before.

### User Story 4 - Asks already met (Priority: P3)

AC-2 and AC-4 are met by passed features; this feature names their tests so the ledger can record them.

**Acceptance Scenarios**:

1. **Given** the genre review of a style with a human-referenced band, **When** it is built, **Then** each band target shows the value against the band, cites the source and carries "soft reference, not quality" (core.r6_style_bands, core.r6_genre_soft_ranges).
2. **Given** a critique text with a false claim and an uncheckable remark, **When** it is checked against the song's facts, **Then** the false claim is marked contradicted and the remark is labelled not checkable and not marked (cli.r6_critique_check, core.r6_critique_match).

### Edge Cases

- Confidence recorded but no cited notes: "confidence 0.6; no notes cited".
- Cited notes but no confidence: "confidence not recorded; 2 of 2 cited notes present".
- A finding of bars 1-8 that cites notes is not whole-song: it navigates to its notes.
- A song with no bars (empty score): no finding is whole-song; navigation behaves as before.
- `mgl.arr.too_many_tracks` in a plan with no TRACK line (not possible from the check, but text edits may race): no fix is offered.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every finding in the role findings view MUST carry a support statement built only from what was recorded: the confidence (if any) and the count of cited notes present out of cited notes (if any); with neither it reads "support not recorded".
- **FR-002**: The findings panel MUST show the support statement in its own "Support" column right after Severity, and each finding's text line MUST contain it right after the severity.
- **FR-003**: A finding MUST be whole-song when the song has at least one bar, the finding cites no notes, and its bars run from bar 1 to the song's last bar or beyond.
- **FR-004**: A whole-song finding's Where text MUST read "whole song" (after the track name when it has one) instead of the bar range.
- **FR-005**: Activating a whole-song finding MUST NOT request navigation; the status MUST say the finding is about the whole song and the view stays where it is.
- **FR-006**: `mgl.arr.too_many_tracks` MUST get a text fix that inserts `CHANNELS REPEAT` on its own line right before the first TRACK statement, offered only for MGL text (not MGL JSON, whose fixes must name an existing member) that has no CHANNELS statement yet; the code joins the list of fixed codes.
- **FR-007**: The fix MUST leave every other byte of the plan unchanged and the fixed plan MUST have no `mgl.arr.too_many_tracks` and no new error.
- **FR-008**: Viewing and fixing MUST contact no provider; viewing stores nothing.
- **FR-009**: The new column has the accessible header "Support" and is reached by the table's existing keyboard route (Tab to the table, arrow keys between cells, Enter to activate); no new shortcut is added, so no Alt shortcut can clash.
- **FR-010**: AC-2 and AC-4 MUST be proved by the named passing tests listed in User Story 4; no output of those features changes.

### Key Entities

- **Support statement**: words built from a finding's recorded confidence and cited-note counts.
- **Whole-song finding**: a finding that covers every bar of the song and cites no notes.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of findings in the view show both a severity statement and a support statement.
- **SC-002**: A planted view with the support statement removed, and a planted whole-song finding that navigates, are both rejected by the tests.
- **SC-003**: The channel-overflow fix turns a refused plan into an accepted one with 0 new errors, and the fixed-code list grows by exactly one code.
- **SC-004**: The two proved asks (AC-2, AC-4) each name at least one passing test.

## Assumptions

- "Support" is the evidence the finding rests on as recorded (confidence and cited notes); it is not a quality reading and is never recomputed.
- The existing fix list and the editor's Fix button (MG-750 fixes, shown by the MGL editor) carry the new fix with no editor change.
- "Channel overflow" is `mgl.arr.too_many_tracks`, the only diagnostic for running out of MIDI channels.
