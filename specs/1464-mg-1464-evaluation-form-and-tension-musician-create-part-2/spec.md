# Feature Specification: sonata sections from the af_sonata engine

**Feature Branch**: `feat/w1-g014-evaluation`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: MG-1464 "evaluation: form and tension, musician: create (part 2: generator engine
(af_sonata))", split from CAP-0142. AC-2: The af_sonata engine realises the sections of the classical_sonata_allegro
template (exposition with two themes and a transition, development, recapitulation with theme 2 in the home key, coda)
instead of three plain blocks. Test `core.engine.sonata_sections` [fail: the engine still emits three plain blocks, or
theme 2 stays in the dominant in the recapitulation].

## Clarifications

### Session 2026-12-18

Autonomous run (CLAUDE.md: reversible choices take the recommended option and are recorded as lead decisions).

- Q: Where does the one theme pair come from in a song? → A: From one random stream per part for the whole song (the
  part's name plus "#sonata"), so the same seed gives the same themes and the other parts' draws are unchanged.
- Q: How are the bars of `exposition_repeat` split among its four roles? → A: In the exposition's proportions (theme 1,
  transition, theme 2, closing bar counts), largest remainder first, each role at least one bar while bars last.
- Q: Do section energy and declared tension still apply to the plan's notes? → A: Yes; the plan only replaces the
  engine call, and every later per-section step (velocity scaling, tension, guards, role filtering) runs as before.
- Q: What happens when the plan cannot be realised (register under 12 semitones, fewer than eight scale pitches, or
  over the step budget)? → A: The song falls back to the existing per-section route for that part, with a report note
  naming the reason; no silent change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A sonata song whose line follows the sonata plan (Priority: P1)

A musician generates a song with the sonata-allegro form template and gives one part the sonata engine. Today the engine
starts again in every section with fresh material: every section gets its own short "theme, second theme, development"
cycle, so the song is a row of unrelated blocks and the form's labels mean nothing to the line. After this feature the
engine reads the form: the same first theme opens the exposition and returns in the recapitulation, the second theme is
heard in the dominant in the exposition and in the home key in the recapitulation, the transition moves from home to
the dominant, the development works on fragments of the first theme, and the coda closes at home.

**Why this priority**: It is the whole feature; the template's section labels promise this plan.

**Independent Test**: Realise the sonata plan for a part over the template's sections and compare the sections bar by
bar (same rhythm, scale-step distance between statements).

**Acceptance Scenarios**:

1. **Given** the classical_sonata_allegro sections and a seed, **When** the sonata engine realises them, **Then** every
   bar of `theme1` and of `recap_theme1` states the same first theme at home (same rhythm, same pitches).
2. **Given** the same realisation, **When** `theme2` and `recap_theme2` are compared, **Then** each bar has the same
   rhythm, and every note of `theme2` is exactly four scale steps (the dominant) above the matching note of
   `recap_theme2`; `recap_theme2` is in the home key.
3. **Given** the same realisation, **When** the `transition` bars are read, **Then** they rise by scale steps from home
   and reach the dominant (four steps) by the last bar.
4. **Given** the same realisation, **When** `development` is read, **Then** its bars are fragments of the first theme at
   changing scale steps (not a restatement of either theme), and `coda` ends at home with the first theme.
5. **Given** a song generated with the sonata-allegro template and the sonata engine on a part that plays in those
   sections, **When** the song is generated, **Then** that part's line follows the plan above (one theme pair for the
   whole song) and the generation report says the engine realised the sonata sections.
6. **Given** any other form (or the engine used outside a song), **When** the engine runs, **Then** its output is
   exactly what it was before this feature.

### Edge Cases

- `exposition_repeat` restates the exposition (theme 1, transition, theme 2, closing) in its own bars, in the same
  proportions as the exposition; when its length equals the exposition's, it is an exact repeat.
- A section label the plan does not know, inside a sonata form, is treated as development material.
- A section shorter than its plan (for example a one-bar transition) still starts at home and its last bar is in the
  dominant when it has more than one bar; a one-bar transition is in the dominant.
- A one-bar retransition is at home (its last bar is its only bar); a one-bar coda is the closing statement only.
- Sections where the part does not play (the template's role list) stay silent, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The system MUST recognise a sonata form: a section list that contains the labels `theme1`, `theme2`,
  `development`, `recap_theme1` and `recap_theme2`.
- **FR-002**: For a sonata form, the sonata engine MUST realise one plan over the whole form from one theme pair
  (first theme, second theme), each section playing its role: `introduction` (opening half of theme 1, twice per bar,
  at home); `theme1` and `recap_theme1` (theme 1 at home); `transition` (half of theme 1; bar j of n is floor(4·j/(n−1))
  steps up, so it starts at home and its last bar is four steps up; a one-bar transition is four steps up); `theme2` (theme 2 four steps up); `closing` (half of theme 1 four steps up);
  `exposition_repeat` (the exposition again, see Edge Cases); `development` (half of theme 1 at 4, 3, 2, 1 steps,
  repeating); `retransition` (half of theme 1 four steps up, the last bar at home); `recap_theme2` (theme 2 at home);
  `coda` (theme 1 at home, the last bar the opening half twice at home, as a close).
- **FR-003**: In song generation, a part whose engine is the sonata engine in a song with a sonata form MUST take each
  section's notes from that one plan, and the report MUST carry one note per such part.
- **FR-004**: Every other use of the sonata engine (other forms, one section at a time, the catalog, MGL) MUST give
  exactly the output it gave before this feature.
- **FR-006**: When the plan cannot be realised, the part MUST use the existing per-section route and the report MUST
  name the reason.
- **FR-005**: The feature MUST stay in the Qt-free, network-free core and be deterministic for a seed.

### Key Entities

- **Theme pair**: theme 1 and theme 2, one-bar lines drawn once from the seed.
- **Section role**: what a labelled section plays (theme 1, transition, theme 2, closing, development, retransition,
  recapitulation, coda, introduction).
- **Scale step**: one position along the key's scale inside the part's register; four steps up is the dominant.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the acceptance test, 100% of the notes of `theme2` sit exactly four scale steps above the matching
  notes of `recap_theme2`, with identical rhythm.
- **SC-002**: 100% of the bars of `theme1` and `recap_theme1` are identical statements of theme 1.
- **SC-003**: The engine's output for every other form is unchanged (the existing engine tests keep passing unchanged).

## Assumptions

- "Three plain blocks" is the current per-section behaviour: every section restarts the engine's own short
  theme / second theme / development cycle with new material.
- The dominant is four scale steps above home (a fifth in diatonic scales), as the engine already uses.
- Only song generation passes the form to the engine in this feature; MGL and the MCP tools keep the one-section call.
