# Feature Specification: MG-451 Plan card

**Feature Branch**: `451-mg-451-plan-card`

**Created**: 2026-12-01

**Status**: Draft

**Input**: User description: "MG-451 Plan card: Show song structure, chords, themes, tracks and estimated duration in plain language. Define prioritized user journeys, functional and nonfunctional requirements, non-goals, error states, data ownership and acceptance: MGL advanced view matches canonical AST; no auto mutation. Preserve existing functionality and approved Round 3 decisions."

**Dependency and data ownership**: Depends on MG-450 (prompt history), MG-447 (brief and ticket) and the existing
MGL plan language (MG-151..MG-162) and offline lead composer (MG-203). A plan is either the accepted plan stored with
the current song version, or a preview plan produced offline from the musician's brief. The plan card only reads: it
never changes the song, the plan, the brief draft or any stored record. Accepting, editing or rejecting a plan belongs
to later features (MG-452 plan editing).

## Clarifications

### Session 2026-12-01

Autonomous run (worktree agent rules): documented reversible defaults, not owner approvals. No owner blocker found.

- Q: What does "matches canonical AST" mean exactly? → A: The advanced text is the existing MGL text formatter's output for the plan; reading it back with the MGL parser gives a document for which the existing structural equality (`sameAst`) holds against the displayed plan, and the canonical JSON forms are byte-identical.
- Q: How is the duration estimated? → A: Sum over bars of the bar length in quarter notes (numerator x 4 / denominator, meter in force at that bar) times 60 / tempo in force at that bar's start (tempo changes at a bar boundary apply from that bar); sections give the total bar count; rounded to the nearest second and shown as "about M min S s (estimate)"; a plan without sections has no duration.
- Q: Which plan is shown when the song has both an accepted plan and a brief? → A: The accepted (or detached) plan of the current version by default; "Preview plan from brief" switches to the offline preview and says so; switching back shows the stored plan again. Nothing is stored either way.
- Q: How are chords listed per section? → A: The section's harmony (by name, or the harmony named "main" when the section names none and it exists) expanded bar by bar (repeat groups unrolled, at most 64 bars listed then "and N more bars"); several chords in one bar are joined with spaces.
- Q: Is the brief preview planned with a provider? → A: No: only the offline lead composer (deterministic, seed 1); no provider is contacted in this feature.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Understand the plan in plain words (Priority: P1)

The musician sees a card that explains the plan in everyday language: the song's sections in order (name, kind, bars,
energy), the chords of each section, the themes and how they are developed, the tracks and their instruments or roles,
the key, tempo and meter, and the estimated duration (for example "about 3 min 20 s").

**Why this priority**: The musician must understand what will be composed before approving anything (human control).

**Independent Test**: For fixture plans, every section, chord, theme and track in the plan appears on the card in plan
order, and the estimated duration equals the oracle computed from bars, meter and tempo.

**Acceptance Scenarios**:

1. **Given** a plan with 6 sections, 2 harmonies, 1 theme and 5 tracks, **When** the card is shown, **Then** it lists the 6
   sections in order with bars, the chords per section, the theme and the 5 tracks.
2. **Given** a plan with a tempo change or a meter change, **When** the duration is estimated, **Then** the estimate
   follows the changes and says it is an estimate.
3. **Given** a plan without sections, **When** shown, **Then** the card says the plan has no sections yet instead of
   inventing any.

---

### User Story 2 - The advanced view is the exact plan (Priority: P1)

An "Advanced" toggle shows the plan as MGL text. That text is the canonical formatting of exactly the plan the card
describes: reading it back gives the same plan, unchanged.

**Why this priority**: Acceptance gate ("MGL advanced view matches canonical AST").

**Independent Test**: For every fixture and generated plan, parsing the advanced text yields a plan equal to the
displayed one; the card fields are computed from that same plan.

**Acceptance Scenarios**:

1. **Given** any plan, **When** the advanced view is opened, **Then** its text parses back to the identical plan.
2. **Given** the advanced view, **When** the musician looks at it, **Then** it is read-only.

---

### User Story 3 - Looking changes nothing (Priority: P1)

Showing the card, previewing a plan from the brief and opening the advanced view never change the song, its plan, its
drafts or its history, and never contact a provider.

**Why this priority**: Acceptance gate ("no auto mutation").

**Independent Test**: Record the workspace fingerprint (version token, checkpoints, events, drafts, history), use every
card action, compare: identical; transport counters unchanged.

**Acceptance Scenarios**:

1. **Given** an open song, **When** the card shows the accepted plan, **Then** the song version and every record are
   unchanged.
2. **Given** a brief, **When** "Preview plan" is used, **Then** an offline preview plan is shown and nothing is stored.

### Edge Cases

- No accepted plan (plan state none) and no brief: the card says there is no plan yet.
- A detached plan (the score was edited after the plan): the card shows it with a clear "detached: reference only"
  notice and the stored reason.
- The brief cannot be planned (for example an unknown genre or an imitation request): the card shows the planner's
  refusal and no preview.
- Very long plans (64 sections, 32 tracks) are summarised without truncating names; lists stay complete.
- Roman-numeral harmonies are shown as written (not converted to chord symbols).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The card MUST describe, in plan order, every section (name, type when given, bars, energy when given),
  the chords of each section's harmony, every theme (name, motif length, development or transforms), every track (name,
  instrument or role), the key, tempo(s), meter(s) and the estimated duration.
- **FR-002**: The estimated duration MUST be computed from the plan's bars, meters and tempos (seconds, rounded to the
  nearest second) and labelled an estimate.
- **FR-003**: The advanced view MUST show the canonical MGL text of the same plan; parsing that text MUST give a plan
  equal to it.
- **FR-004**: The card MUST be derived only from the plan; every listed item MUST correspond to a plan element.
- **FR-005**: Showing, previewing and opening the advanced view MUST NOT modify the song, plan, drafts, history or any
  record and MUST NOT contact any provider.
- **FR-006**: The source of the shown plan (accepted, detached reference, or preview from the brief) MUST be stated.
- **FR-007**: The card's controls MUST have accessible names and keyboard access; the advanced view is read-only.

### Key Entities

- **Plan card**: title, source, key, tempo and meter summary, sections (with chords), themes, tracks, estimated seconds,
  plain-language lines, advanced text.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For 100% of fixture and generated plans, the advanced text parses back to an equal plan.
- **SC-002**: For every fixture plan, the listed sections, chords, themes and tracks equal the plan's elements in order.
- **SC-003**: Estimated durations equal the oracle for every fixture (including tempo and meter changes).
- **SC-004**: Using every card action changes 0 stored records and makes 0 outbound requests.

## Assumptions

- The preview plan uses the existing offline lead composer with the brief's fields (MG-447 conversion); it is shown,
  never stored, in this feature.
- Chords come from the plan's harmony statements (expanded repeats); a section without a harmony shows "no chords set".
- The card panel is undocked; docking belongs to MG-402..406.

## Non-goals

- No plan editing, approval or rejection (MG-452).
- No generation of notes; no musical-quality claims.
