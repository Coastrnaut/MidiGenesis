# Feature Specification: A warning about renamed parts only when a part was renamed

**Feature Branch**: `feat/mg-5371-5375`

**Created**: 2026-12-30

**Status**: Draft

**Input**: MG-5373: a compile over an earlier song (`mgl compile --base`) warns about renamed parts by comparing the parts place by place. A part added in front moves every other part one place on, so the warning can name
parts that nobody renamed. The warning is to be made from the names: which names are gone and which are new. The help and the warning are to say what the stable mode (`--seed-keys position`) keeps and what it doesn't.
Taken out of MG-4160 (research, 2026-12-30, and an outside reader of the gate).

## Clarifications

### Session 2026-12-30

Answered by the building agent with the default that is easiest to change back; no person was asked.

- Q: One part is taken out and another one is added in the same edit. Is that a rename? → A: The names can't tell, so the warning is given and says "renamed or replaced". The new part has new notes either way.
- Q: Is a part named that has no engine notes? → A: Yes. Every new and every missing name is listed; a list that leaves names out would have to say why.
- Q: Is there a warning in the stable mode when parts moved? → A: No, that is outside this feature. The help and the warning say it before a person chooses the mode.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - No false alarm when parts are added, removed or moved (Priority: P1)

A musician adds a part in front of the others, takes one out or changes their order, and compiles over the earlier song. The other parts keep their notes, and no warning says otherwise.

**Why this priority**: a warning about parts that didn't change makes a person distrust the true one.

**Independent Test**: compile a plan with parts X, A, B over a song with parts A, B.

**Acceptance Scenarios**:

1. **Given** a song with parts A and B, **When** a plan with X, A, B is compiled over it, **Then** there is no warning about renamed parts.
2. **Given** a song with A and B, **When** a plan with only A, or only B, is compiled over it, **Then** there is none.
3. **Given** a song with A and B, **When** a plan with B, A is compiled over it, **Then** there is none.

---

### User Story 2 - One warning that names every renamed part (Priority: P1)

A musician renames one or more parts and compiles over the earlier song. One warning names the old and the new names and says that the notes of the new ones are drawn again.

**Why this priority**: this is what the warning is for.

**Independent Test**: rename two parts of a song and add a third in front; read the messages.

**Acceptance Scenarios**:

1. **Given** a song with DRUMS, **When** a plan that has BEATS instead is compiled over it, **Then** one warning names DRUMS and BEATS.
2. **Given** two renamed parts, **When** compiled, **Then** one warning names both old names and both new names, in the order of the song and of the plan.
3. **Given** a renamed part that also moved, **When** compiled, **Then** the warning is there all the same.
4. **Given** a renamed part and an output file that can't be written, **When** compiled, **Then** the warning stands before the error, and the exit code is the one that the same failure has without a renamed part.

---

### User Story 3 - The help says what the stable mode keeps (Priority: P2)

A musician reads in the help or in the warning what `--seed-keys position` does, before choosing it.

**Why this priority**: the stable mode goes by the place of a part. A person who adds a part in front under it loses the notes that the default mode would have kept.

**Independent Test**: read the help, the command guide and the warning.

**Acceptance Scenarios**:

1. **Given** the help of `mgl compile`, **When** it is read, **Then** it says that the stable mode keeps the notes when a part is renamed, and not when parts are added in front, removed or moved.
2. **Given** the warning, **When** it is read, **Then** it says the same and that the mode must be used from the first compile on.

### Edge Cases

- One part removed and another one added: the names can't tell this from a rename, so the warning says "renamed or replaced".
- More new names than missing names (one rename and one added part): the warning names them all, because the names don't tell which is which.
- A name that differs only in upper and lower case is another name, as everywhere in a plan.
- No base song, or the stable mode: no warning, as today.
- A plan whose compile is refused gets no such warning; its errors are shown as today.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The warning MUST be given when the plan has a part name that the base song lacks and the base song has a part name that the plan lacks, and only then.
- **FR-002**: There MUST be at most one such warning per compile. It MUST name every missing name (in the order of the song) and every new name (in the order of the plan).
- **FR-003**: The warning MUST keep its code, MUST be printed before the first file is written and MUST NOT change the exit code.
- **FR-004**: The warning and the help MUST say of the stable mode that it keeps the notes when a part is renamed, and not when parts are added in front, removed or moved. The warning MUST also say that the mode has to be used
  from the first compile on. The command guide MUST have the words of the help.
- **FR-005**: The notes of every compile MUST stay as they are, in both modes.
- **FR-006**: The rule of FR-001 and FR-002 MUST exist once, so that the studio's windows can use the same one (MG-5374, whose tests read the same names in both windows).

### Key Entities

- **Renamed or replaced parts**: the names that the base song has and the plan lacks, and the names that the plan has and the base song lacks. Empty on one side means that no part was renamed.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Adding in front, adding at the end, removing and moving parts give 0 warnings about renamed parts.
- **SC-002**: One, two and a moved renamed part give exactly 1 warning, which holds every old and new name.
- **SC-003**: The help, the command guide and the warning hold both halves of the sentence about the stable mode.
- **SC-004**: Each of the 24 committed main plans (tests/fixtures/r6/main/songs) compiles with seed 1 to the same MIDI bytes as with the program built from b35c9408ae, the last commit without this feature's code, in both modes. Compared once; the log
  has both sha256 lists. The test `cli.mg4160.same` stays the lasting check of the default mode.

## Assumptions

- A part without engine notes (written phrases only) is named too when its name changed: the message speaks of the engine notes that the new parts have.
- The stable mode itself isn't changed, and it isn't stored with a song.
- Parts that move or are added can still sound different where a rule looks at several parts at once; this message is only about notes drawn again because of a name.
- No provider and no network are concerned.
