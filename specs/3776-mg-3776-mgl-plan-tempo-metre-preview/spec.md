# Feature Specification: Plan view tells a tempo reset from an override, and shows metre conflicts before generation

**Feature Branch**: `feat/g-studio-window-2` (spec directory `specs/3776-mg-3776-mgl-plan-tempo-metre-preview`)

**Created**: 2026-12-20

**Status**: Draft

**Input**: MG-3776 (split from MG-1412 AC-6 and AC-8 under cycle-time rule 7 and owner decision 322). AC-6: The plan
view labels a tempo reset (returning to the song tempo) differently from an intentional tempo override. Test
`gui.plan.tempo_reset_vs_override` [fail: Both show as the same tempo change.] AC-8: A section metre conflict (for
example a theme in 4/4 placed in a 3/4 section) is shown in the plan preview before generation starts. Test
`gui.plan_preview.metre_conflict_before_generation` [fail: The conflict appears only after generation.]

## Context

The plan card (MG-451) is the studio's plain-language view of a song plan. It is shown for the accepted plan of the
current version, for an offline preview planned from the brief, and for a stored AI plan at plan review, before the
musician approves and generation starts. Today every tempo change after the first reads "changing to X BPM at bar N",
whether it returns to the song's tempo or sets a new one. A theme written in its own metre (for example 4/4) that a
track plays in a section of another metre (3/4) is regrouped bar by bar during generation (MG-1400) without the plan
saying so.

## Clarifications

### Session 2026-12-20

Resolved by the agent with documented defaults (autonomous run, never asked; reversible).

- Q: What is "the song tempo"? → A: The first tempo of the plan (bar 1). A later change to exactly that tempo is a
  tempo reset; a change to any other tempo is a tempo override. A change to the tempo already in force (no change) is
  shown as "stays at X BPM" and is neither.
- Q: Which tempo values count as equal? → A: Values that print the same at the card's precision (whole BPM or one
  decimal); 120 and 120.0 are equal.
- Q: What is a metre conflict? → A: A track that plays a theme (or a theme derived from one by FROM) with its own METER
  in a section where at least one bar has another length. This is the same rule generation uses to regroup the theme,
  so the plan names exactly the places generation will regroup.
- Q: Is a metre conflict an error that blocks approval? → A: No. Generation already handles it by regrouping each
  written bar into one bar of the section. The plan card names it as a conflict so the musician sees it and can change
  the theme or the section before approving.
- Q: Where is it shown? → A: In the plan card's plain-language lines (every place the card appears: accepted plan,
  preview from the brief and the AI plan at plan review) and as a structured list on the card for other readers.
- Q: Does the MGL text change? → A: No. Only the description changes; the "Advanced" MGL text is the same plan as
  before.
- Q: When two tracks play the same conflicting theme in one section, how many conflicts are listed? → A: One per track
  and section, in track order then section order, so each place generation regroups is named once.
- Q: Are the labels carried by colour or a symbol? → A: No, by words only (the card is text a screen reader reads);
  "tempo reset" and "tempo override" are the labels.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - See whether a tempo change returns home or goes somewhere new (Priority: P1)

A musician reviews a plan at 96 BPM that speeds up to 120 BPM at bar 9 and comes back to 96 BPM at bar 17. The plan
card says the change at bar 9 is a tempo override to 120 BPM and the change at bar 17 is a return to the song tempo of
96 BPM (a tempo reset).

**Why this priority**: a reset and an override mean different things for the music; the plan should not hide which is
which (AC-6).

**Independent Test**: build the plan card of a plan with one override and one reset and read its lines and its list of
tempo changes.

**Acceptance Scenarios**:

1. **Given** a plan at 96 BPM with TEMPO 120 at bar 9 and TEMPO 96 at bar 17, **When** the plan card is shown,
   **Then** bar 9 is labelled a tempo override and bar 17 a tempo reset, in words, and the two labels differ.
2. **Given** a plan with only one tempo, **When** the plan card is shown, **Then** no change is listed.
3. **Given** a plan whose second tempo change sets a third value (96, 120, 110), **When** the card is shown, **Then**
   both changes are overrides.

### User Story 2 - See a metre conflict before generating (Priority: P1)

A musician reviews a plan where a theme is written in 4/4 and a track plays it in a 3/4 section. Before approving, the
plan card names the conflict: the section, the track, the theme, the theme's metre and the section's metre, and says
what generation will do (each written bar becomes one bar of the section).

**Why this priority**: today the musician learns about it only by listening to the generated song (AC-8).

**Independent Test**: build the plan card of such a plan (no generation runs) and read the conflict line and list;
show the same plan as an AI proposal at plan review in the studio window and read the card there.

**Acceptance Scenarios**:

1. **Given** a plan with THEME T in METER 4/4 played by track LEAD in a 3/4 section B, **When** the plan card is built,
   **Then** it lists one metre conflict (section B, track LEAD, theme T, 4/4 against 3/4) and a line in words saying so,
   and nothing has been generated.
2. **Given** the same theme played only in 4/4 sections, **When** the plan card is built, **Then** no metre conflict is
   listed.
3. **Given** a theme without its own METER, **When** the plan card is built, **Then** no metre conflict is listed.
4. **Given** the AI flow at plan review with such a plan stored, **When** the studio shows the plan card, **Then** the
   conflict line is visible on the card while the song is still unchanged (no generated notes).

### Edge Cases

- A section that changes metre in its middle: it is a conflict when any of its bars has a length other than the
  theme's written bar.
- A muted cell or a track that runs an engine instead of a theme: no conflict.
- A theme derived with FROM from a theme with a METER inherits that metre.
- A plan that does not build a timeline or arrangement (invalid plan): no conflict list; the card still shows the rest.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan card MUST list each tempo change after the first with its bar, its tempo and its kind: reset
  (back to the song tempo), override (another tempo) or unchanged.
- **FR-002**: The plan card's lines MUST describe a reset and an override in different words, each naming the bar and
  the tempo ("returns to the song tempo of 96 BPM at bar 17 (tempo reset)", "changes to 120 BPM at bar 9 (tempo
  override)").
- **FR-003**: The plan card MUST list each metre conflict (section, track, theme, theme metre, section metre) using the
  same rule generation uses to regroup a theme.
- **FR-004**: The plan card's lines MUST describe each metre conflict in words and say what generation will do. The
  conflicts are listed once per track and section, in track order then section order.
- **FR-005**: Both MUST be available wherever the plan card is shown (accepted plan, preview from the brief, AI plan at
  plan review) without generating anything and without any provider contact.
- **FR-006**: The plan's MGL text, the estimate and the other lines MUST stay as they are.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For a plan with one reset and one override, the two are labelled with different words in 100% of runs.
- **SC-002**: For a plan with a 4/4 theme in a 3/4 section, the conflict is on the card before any generated note
  exists; a plan without one shows none (no false conflict in the tested plans).
- **SC-003**: The tests `gui.plan.tempo_reset_vs_override` and `gui.plan_preview.metre_conflict_before_generation`
  pass.

## Assumptions

- The plan card is "the plan view" and "the plan preview" of the acceptance text.
- Tests use planted MGL plans and the scripted mock provider; nothing is sent over a network.
