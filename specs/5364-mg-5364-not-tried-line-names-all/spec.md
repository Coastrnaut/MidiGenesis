# Feature Specification: The not-tried line names every grammar item

**Feature Branch**: `feat/mg-5364-not-tried-names-grammar`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5364: "the not-tried line leaves out ENDING and KEY_CHANGE (MG-4184)". AC-1: "the line names every grammar item the page names (owner words W6)".
Source: a reader's finding N1 on MG-4184.

## Confirmed fault (read on b8f8474f4c)

`midigenesis mgl validate PLAN --value-ranges` puts other numbers in the place of a plan's numbers and says which of them change no note. Its last line,
`not tried:`, names the settings that it never touches, so that nobody reads silence as "this setting matters". That line has 18 names. They come from the
keyword table of the grammar page (docs/mgl/grammar.md), and that table holds only reserved words. The rules on the same page have 14 more settings:
ANCHOR, ARRANGE, CHANNELS, CUE, DRUM_MAP, ENDING, GENRE, INTENSITY, KEY_CHANGE, MAX_LEAP, POLYPHONY, SCALE, STYLE and TUNING. For these a person still reads
"tried, and it matters".

Two more things are silent in the same way: the second number of `ENERGY a TO b`, and a track's `PARAM` that isn't a value of its engine (`density_mode`,
`energy_entry`). Neither is tried and neither is named.

## Clarifications

### Session 2026-12-30

Answered with reversible defaults; no question went to the owner.

- Q: Which part of the page decides what a setting is? → A: Its rules: each choice of a SECTION item, of a level of single bars, of a TRACK item and of an IN
  override, and each statement under "Header and global statements" but COMPOSITION, which is a title. `IN` itself is left out: it only holds overrides.
  The length in `SECTION A 4 BARS` is left out too: like the section's name it is part of the SECTION statement, not one of its items.
- Q: Are the insides of HARMONY, THEME, PHRASE and PATCH named too (MOTIF, CADENCE, BEND ...)? → A: No. The line names HARMONY and THEME as a whole, as today;
  the owner's words W6 have no others. PHRASE and PATCH write notes out, they aren't settings with a neighbouring value.
- Q: Is the end of `ENERGY a TO b` named or tried? → A: Tried, like its start. The line has only the word ENERGY for both, and ENERGY counts as tried.
- Q: How is a PARAM named that isn't a value of the engine? → A: `PARAM name`, in its alphabetical place, only for a plan that has it. PARAM as a whole is tried.
- Q: May the new line reach people before the owner has seen it? → A: No (ruling 555). The branch waits for the owner's answer on W6; the text is W6 to the letter.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The line leaves no setting out (Priority: P1)

A person asks which numbers of a plan change nothing and reads in the last line everything that the command didn't look at.

**Why this priority**: a missing name turns "not looked at" into "it matters".

**Independent Test**: run the command on any plan that compiles and compare its last line with the rules of the grammar page.

**Acceptance Scenarios**:

1. **Given** a plan without a PARAM, **When** the command runs, **Then** its last line is `not tried: ` and the 32 names of the contract, in alphabetical order.
2. **Given** the rules of the grammar page, **When** they are compared with the line, **Then** each setting is either one of the six that are tried (DENSITY,
   ENERGY, PARAM, REGISTER, TENSION, VARIATION) or named in the line, never both and never neither, and the line holds no other word.
3. **Given** a setting that is added to the page's rules later, **When** the tests run, **Then** they fail until it is tried or named.

---

### User Story 2 - A PARAM that isn't tried is named (Priority: P2)

A person whose track has `PARAM density_mode = 1` reads that this value wasn't tried.

**Why this priority**: the line counts PARAM as tried, which is wrong for these two values only.

**Independent Test**: run the command on a plan with such a PARAM on a track and one inside an IN block.

**Acceptance Scenarios**:

1. **Given** a track with `PARAM density_mode = 1`, **When** the command runs, **Then** the last line has `PARAM density_mode` between `MUTE` and `PICKUP`.
2. **Given** a track with `PARAM energy_entry = 0.2` and an IN block with `PARAM density_mode = 1`, **When** the command runs, **Then** the last line has both names, each once.
3. **Given** a PARAM that is a value of its engine, **When** the command runs, **Then** the last line doesn't name it.

---

### User Story 3 - The end of an energy ramp is tried (Priority: P2)

A person with `ENERGY 0.2 TO 0.9` learns whether the 0.9 matters.

**Why this priority**: the line says that ENERGY is tried.

**Independent Test**: a section with one note at its start, so that only the start of the ramp is heard.

**Acceptance Scenarios**:

1. **Given** that section, **When** the command runs, **Then** it prints `section A ENERGY TO 0.9: the same notes from 0 to 1 (11 values tried)` and no line
   for the start of the ramp.
2. **Given** `ENERGY 0.5` without a second number, **When** the command runs, **Then** one number is tried, as today.

### Edge Cases

- A plan that doesn't compile: the error and exit code of today, and no `not tried` line.
- More numbers than the limit of 40: the end of a ramp counts as one number, and the count of numbers that were left out is printed as today.
- The same PARAM on two tracks: named once.
- The page holds the rules twice (a second, older copy at its end): a setting counts when either copy has it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The last line MUST be `not tried: ` and, separated by a comma and a space and in alphabetical order, every setting that the command doesn't try.
- **FR-002**: The settings MUST be those of the grammar page's rules, as the first clarification says, less the six that are tried.
- **FR-003**: A PARAM of the plan, on a track or in an IN block, that isn't a value of its engine MUST be in the line as `PARAM name`, once.
- **FR-004**: For `ENERGY a TO b` both numbers MUST be tried, the second as `section S ENERGY TO`.
- **FR-005**: The plan, its notes, the exit codes and the other lines MUST stay as today; the command writes nothing.

### Key Entities

- **Setting**: a word that starts an item of a SECTION, a level, a TRACK or an IN override, or a statement for the whole song other than its title.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: All 38 settings of the grammar page are accounted for: 6 tried and 32 named.
- **SC-002**: Both PARAMs that belong to no engine are named for a plan that has them, and no other is.
- **SC-003**: `ENERGY a TO b` gives two numbers.
- **SC-004**: The plan file and the song made from it keep their bytes.

## Assumptions

- MG-4184 stays as it was accepted; its folder isn't edited. This feature replaces its choice of the keyword table.
- The held-back commit 10a2539d9d has most of this change and is the starting point.
- The page's rules are complete. A setting that the program knows and the page doesn't is outside this feature.
