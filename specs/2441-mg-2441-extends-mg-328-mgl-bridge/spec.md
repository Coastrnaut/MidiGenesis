# Feature Specification: Section lengths on the plan screen after the plan is detached (extends MG-328)

**Feature Branch**: `feat/r7-g047-mgl`

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-2441 (R8-168, CX013-0206), rule-8 addition to the passed MG-328 MGL bridge. AC-1: update section duration after detaching plan @ plan-screen. Test backlog.r8_168.ac01 [fail: MG-328 behaviour reverted to its passed state]."

## Clarifications

### Session 2026-12-21

- Q: Should reading the plan view ever store the updated plan or re-attach it? → A: No (recommended; autonomous run, lead default). It is shown only; the person compiles it explicitly through the existing previewed compile (MG-328 rule: no recompile over hand edits).
- Q: Which plan screens get the new fields in this feature? → A: The core plan view (every caller reads it) and `midigenesis studio plan show`. The MCP workspace status and the Qt studio's plan status read the same core view and keep their current fields; showing the list there is a proposed follow-up (other slots own src/mcp and the Qt panels in this wave).
- Q: How is a song section matched to a plan section? → A: By name (song section label = plan section name, as the compiler writes it); the first song section with that label counts.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The plan screen shows the song's section lengths after a detach (Priority: P1)

A musician compiled a plan with a chorus of 4 bars, then edited the song by hand, which detached the plan (MG-328). Later
the musician lengthened the chorus to 6 bars in the song. Today the plan screen keeps showing the reference plan with
`SECTION CHORUS 4 BARS`, so the plan the musician reads disagrees with the song and nothing says so. After this feature
the plan screen of the detached plan lists the chorus with its plan length (4 bars) and its song length (6 bars), and
offers an updated plan text in which the chorus is 6 bars long, ready to be compiled explicitly if the musician wants
the plan back.

**Why this priority**: It is the feature's only acceptance item (AC-1, plan screen); a plan that silently disagrees
with the song misleads the next compile.

**Independent Test**: The ctest `backlog.r8_168.ac01` compiles a plan into a workspace, makes a manual note edit
(the plan detaches), lengthens one section and shortens another in the song, then reads the plan view through the core
plan bridge and through `midigenesis studio plan show`: both sections are listed with plan and song bar counts, the
updated plan text has the song's lengths, the stored reference plan is unchanged and the plan stays detached.

**Acceptance Scenarios**:

1. **Given** a detached plan whose section CHORUS has 4 bars while the song's CHORUS has 6, **When** the plan view is
   read, **Then** it lists CHORUS with plan 4 and song 6, and the updated plan text says `SECTION CHORUS 6 BARS` while
   every other line equals the reference plan text.
2. **Given** the same song, **When** the plan view is read, **Then** the reference plan text is the one stored with the
   version (still 4 bars), the plan state is detached with its first detach reason, and no version was added.
3. **Given** a detached plan whose sections all have the song's lengths, **When** the plan view is read, **Then** there
   is no section list and no updated plan text; `studio plan show` prints exactly the fields it printed before.
4. **Given** an attached plan or no plan, **When** the plan view is read, **Then** it is unchanged.
5. **Given** the planted fault "MG-328 behaviour" (the plan view as the passed MG-328 built it, without section
   lengths), **When** the test runs, **Then** it fails because the lengthened section is not listed.

### Edge Cases

- A plan section with no song section of the same name (renamed or removed in the song): not listed, its line unchanged.
- A song section with no plan section of the same name (added by hand): not listed; the plan text gains no section.
- Two plan sections with the same name cannot occur (MGL forbids it); two song sections with the same label: the first
  in song order is used.
- The updated plan text must itself be valid MGL; if setting a length would make it invalid (for example a length
  outside the allowed range), that section is listed but the updated plan text is left out.
- A section length change that is the only change since the detach (the plan was detached by it): same behaviour.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The plan view of a detached plan MUST list each plan section whose song section of the same name has a
  different bar count, in plan order, with the section name, the plan's bar count and the song's bar count.
- **FR-002**: When the list is not empty, the plan view MUST also give an updated plan text: the canonical reference
  plan text with only those sections' bar counts set to the song's, when that text is valid MGL.
- **FR-003**: Reading the plan view MUST NOT write anything: no version, no change to the stored reference plan, no
  change of plan state or detach reason, no compile.
- **FR-004**: The plan view of attached plans, of songs without a plan, and of detached plans whose section lengths all
  match MUST be unchanged; `studio plan show` prints its new fields (`section_lengths`, `updated_plan_text`) only when
  the list is not empty.
- **FR-005**: The core plan view MUST carry the list and the updated text, so every plan screen that reads it can show
  them; in this feature `studio plan show` prints them (MCP and Qt follow-up, see Clarifications).
- **FR-006**: The ctest `backlog.r8_168.ac01` MUST cover scenarios 1-4 and MUST fail when the plan view is reverted to
  the passed MG-328 behaviour (no section lengths).
- **FR-007**: No new diagnostic code, no network or provider access; the logic stays in the Qt-free core.

### Key Entities

- **Section length difference**: section name, plan bar count, song bar count.
- **Updated plan text**: the reference plan text with differing section lengths set to the song's; a proposal for the
  person, never stored by this feature.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the planted song (one section lengthened, one shortened), 2 of 2 differing sections are listed with
  correct counts on both plan screens (core view and `studio plan show`).
- **SC-002**: The updated plan text differs from the reference text in exactly the 2 changed section lines.
- **SC-003**: 0 versions are added and the stored plan is byte-identical before and after reading the view.
- **SC-004**: With the plan view reverted to MG-328 behaviour, `backlog.r8_168.ac01` fails.

## Assumptions

- Sections are matched by name: the compiler gives each song section the label of its plan section, and the section
  edit operations keep labels.
- The "plan screen" of the acceptance is `studio plan show` over the core plan view; other screens read the same view.
- Offline only: zero outbound connections, 0 USD.
