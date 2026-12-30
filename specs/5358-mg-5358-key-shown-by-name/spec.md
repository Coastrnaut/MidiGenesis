# Feature Specification: The key is shown by its name, not by a number

**Feature Branch**: `feat/mg-5358-key-shown-by-name`

**Created**: 2026-12-29

**Status**: Draft

**Input**: User description: "MG-5358. Three places show the key as a number ("10 major"). They get real key names, by
the shared rule of today." Found by the search for MG-5355 (its research, R7).

## The problem

Inside the program a key is a number from 0 to 11 and a scale. Three texts print that number (two more are left out on purpose, see Assumptions):

| # | Text | Today | After |
|---|------|-------|-------|
| 1 | The comparison of two versions in three lists, row "key" | `0 major -> 10 major` | `C major -> Bb major` |
| 2 | The change line after an imported song's key was corrected | `opening key set to tonic 10 major` | `opening key set to Bb major` |
| 3 | `recipes show ID` | `key 3 major` | `key Eb major` |

Nobody reads "3 major" as E flat major. Today only text 3 reaches a person. Texts 1 and 2 are answers of the program's
core that no window or command shows yet, so this mends them before one does.

## Clarifications

### Session 2026-12-29 (defaults, reversible)

- Q: Does the correction's line keep the word "tonic"? → A: No. "opening key set to Bb major", like "opening meter set to
  6/8" beside it.
- Q: Does the comparison also name the later key changes? → A: No. That row counts them; it isn't a number shown for a key.
- Q: Does `recipes show --json` get a name too? → A: No. A program reads it and the number is its contract.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A recipe's key can be read (Priority: P1)

A person looks at a recipe before using it and reads its key by name.

**Why this priority**: it is the only one of the three that a person sees today.

**Independent Test**: run `recipes show` for a built-in recipe in a flat key and for one in a sharp key; read the key.

**Acceptance Scenarios**:

1. **Given** the built-in R&B recipe (number 3, major), **When** the person runs `recipes show rnb_first_sketch`, **Then**
   the tempo line says `key Eb major`.
2. **Given** the built-in trap recipe (number 1, minor), **When** the person shows it, **Then** the line says
   `key C# minor`.
3. **Given** any recipe, **When** it is shown with `--json`, **Then** the output is the same, byte for byte, as before.

---

### User Story 2 - The comparison and the correction name the key (Priority: P2)

Whoever shows the three-list comparison or the correction's change lines gets a key by name.

**Why this priority**: no window or command shows these texts yet.

**Independent Test**: compare two songs that differ in their key only; correct the key of an imported song; read the texts.

**Acceptance Scenarios**:

1. **Given** two versions, C major and then number 10 major, **When** they are compared, **Then** the notation list has one
   row "key" with the text `C major -> Bb major`, and the other two lists are empty.
2. **Given** an imported song, **When** its key is corrected to number 10 major, **Then** the change line is
   `opening key set to Bb major`.

### Edge Cases

- The same note has another name in another scale: number 3 is `Eb major`, number 1 is `Db major` but `C# minor`.
- Keys with six sharps or six flats: named as the shared rule names them today (`Gb major`, `Eb minor`). When the rule
  changes (MG-5353), these three texts follow by themselves.
- Church modes and other scales: named by the same rule (`Bb mixolydian`). A scale that the rule doesn't know is named as
  the rule names a major key on that note. The scale's own name is printed as before.
- A number outside 0 to 11: the correction refuses it before it writes a line, a song file that has one is refused when it
  is read, and `recipes show` knows only the built-in recipes.
- Key changes later in the song: the comparison counts them (`0 -> 1`). They are counts, not keys, and stay as they are.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The "key" row of the three-list comparison MUST name both keys: note name, space, scale.
- **FR-002**: The key correction's change line MUST be `opening key set to NAME SCALE`, without the word "tonic".
- **FR-003**: `recipes show ID` without `--json` MUST print the recipe's key as `key NAME SCALE`.
- **FR-004**: All three MUST take the name from the program's shared rule for flat or sharp names, so that a later change of
  that rule reaches them without a further change.
- **FR-005**: Only these texts change. What is stored, the JSON answers, the order and number of the rows, the refusal
  texts and every note stay the same.

### Key Entities

- **Key**: a note number from 0 to 11 and a scale. Its name is worked out when it is shown; nothing new is stored.

## Success Criteria *(mandatory)*

- **SC-001**: For all 12 notes in major and in minor (24 keys), texts 1 and 2 show the name of the shared rule; none shows a
  number.
- **SC-002**: All five built-in recipes show their key by name: C major, E major, F major, Eb major, C# minor.
- **SC-003**: `recipes show --json` is unchanged.

## Assumptions

- The names follow the shared rule as it is on the branch point `check/gate-17-all` (d39f6cf120), not MG-5353's change.
- MG-2277's contract (a passed feature) gives the old line "opening key set to tonic T SCALE". This feature replaces that
  one line; `amendments/001.md` in the old spec folder says so, and nothing else there is edited.
- Two more places write a key as a number and are left out on purpose:
  - the pivot chord's label in a made plan, "(pivot: vi in 0M)" (src/generators/tonal_motion.cpp:50, :117). Changing it could change made songs; it
    needs its own id.
  - the lead composer's refusal "unknown key '13 major'" (src/orchestration/specialists/lead_composer.cpp:466). A number outside 0 to 11 has no name.
- Nothing reads these texts back: no other source file, script or user document that was searched holds them (see research).
- Offline: no provider, network, key or cost is involved. No text here is sent to an AI.
