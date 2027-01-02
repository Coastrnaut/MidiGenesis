# Feature Specification: The rock, lo-fi and R&B recipes are described correctly and use existing engines (MG-1443)

**Feature Branch**: `feat/done-main-2-0102` (ledger id MG-1443; written after the fact: the behaviour was already on main)

**Created**: 2027-01-02

**Status**: Draft, for an independent reader

**Input**: MG-1443, AC-1: "fix rock lofi rnb recipe: recipe descriptions correct; role pairings pass." Fail: "Lofi recipe pairs a role with a missing engine."

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A recipe does what its description says (Priority: P1)

A musician picks the rock, lo-fi or R&B first sketch. The description says which instruments play and where the recipe
departs from its genre preset. The recipe must then make a song with exactly those parts.

**Why this priority**: it is the whole request.

**Independent Test**: check the three recipes, then make a song from each.

**Acceptance Scenarios**:

1. **Given** the built-in rock, lo-fi and R&B recipes, **When** they are checked, **Then** there is no finding: every role has
   an engine that exists and fits the role.
2. **Given** the same recipes, **When** a song is made from each, **Then** every role gets its own part, made by the engine
   that the recipe names, and no part is empty.
3. **Given** their descriptions, **When** they are read, **Then** each names the one part that differs from the preset, and none
   claims the preset's engines or, for lo-fi, the preset's laid-back bass.
4. **Given** the rock recipe, whose lead already plays in the intro, **When** its description is read, **Then** it does not say
   that the lead enters after the intro.

### Edge Cases

- A recipe names an engine that does not exist: the check refuses it and names the role.
- A recipe gives a role an engine of another kind, such as a drum engine for the bass: the check refuses it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The rock, lo-fi and R&B recipes MUST pair every role with an existing engine that fits it.
- **FR-002**: A recipe with a missing or unfitting engine MUST be refused, with the role named.
- **FR-003**: Each of the three descriptions MUST name the part that differs from the genre preset and MUST NOT claim what the
  recipe does not do.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 findings for the three recipes; 9 of 9 songs (three recipes, three seeds each) have every part filled.
- **SC-002**: Both planted faults, a missing engine and an unfitting one, are refused.
- **SC-003**: 3 of 3 descriptions say that one part differs, and why.

## Assumptions

- The ledger's title speaks of a brief adherence report; the acceptance speaks of recipes. The acceptance is followed.
- "Correct" means true of the recipe's parts. Whether a sketch sounds good is not claimed.
- A test can hold only chosen words of a description. Whether each whole sentence is true is for the reader to compare.
- MG-1068 built the recipes and their check, MG-1444 the check that a description names a difference. Both are recorded as
  passed. This feature changes two descriptions and adds one check. No song, engine or level changes.
- The ledger's test name `backlog.cap_0129.ac01_fix_rock_lofi_rnb_recipe` does not exist; the tests in the plan stand in for it.
