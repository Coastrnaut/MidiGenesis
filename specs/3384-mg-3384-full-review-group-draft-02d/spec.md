# Feature Specification: MG-3384 Tempo keeps its beat unit (DRAFT-02d)

**Feature Branch**: `feat/r7-g096-studio-cli`

**Created**: 2026-12-22

**Status**: Draft

**Input**: User description: "Full-review group DRAFT-02d (1 ask, pg CX007-0069): a tempo written with a beat unit keeps the unit, the original notation and the elapsed time it implies, in preview and export. AC-1: 72 dotted quarters, three bars of 6/8 last the same as 108 quarters; AC-2: export and re-import keep the elapsed time." Source draft: DRAFT-02d "Tempo keeps its beat unit" (docs/lab/engineering/idea-inventory/cluster-drafts/drafts-002.md at c16e2d982b). Residual of MG-1408 (pass), which already converts a beat-unit tempo to quarter notes per minute and announces both values (core.brief.tempo_beat_unit).

## Clarifications

### Session 2026-12-22

- Q: Where is the elapsed-time proof exposed, a new command or a check? → A: A Qt-free core check only; no new CLI flag or MCP tool (recommended default, autonomous run).
- Q: When does a saved beat unit "disagree" with the plan tempo? → A: When the plan tempo differs by more than 0.01 BPM from the written number times the unit, limited to 40-200 BPM (recommended default).
- Q: What does a range with a beat unit record as written per minute? → A: The midpoint of the written range (63 for "dotted quarter = 60-66"), the same rule as the converted value (recommended default).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A dotted-quarter tempo plays at the time it implies (Priority: P1)

A musician writes "a jig in 6/8, dotted quarter = 72". The song plays three bars in 5 seconds, the same as 108 quarter notes per minute, never the 7.5 seconds that 72 quarters would give.

**Why this priority**: AC-1, the musical meaning of the request.

**Independent Test**: Plan and compose the prompt; the elapsed time of the first three bars in the song and in the preview schedule is 5.000 s (within 1 ms).

**Acceptance Scenarios**:

1. **Given** the prompt "a jig in 6/8, dotted quarter = 72", **When** it is planned and composed, **Then** three bars last 5.000 s in the song's tempo map and in the preview schedule.
2. **Given** a planted song made at 72 quarter notes per minute (the number taken unchanged), **When** the same check runs on it, **Then** the check reports 7.5 s and rejects it.

---

### User Story 2 - The plan keeps the beat unit and the notation (Priority: P1)

The plan the musician reviews says the tempo was written as 72 dotted quarters ("dotted quarter = 72"), beside the 108 quarter-note value it runs at.

**Why this priority**: The draft's artifact: the unit and the original notation are kept, not only the converted number.

**Independent Test**: The algorithmic plan of the prompt carries the beat unit (1.5 quarters), the number as written (72) and the written text; the plan's JSON keeps them through a save and load.

**Acceptance Scenarios**:

1. **Given** the prompt above, **When** planned offline, **Then** the plan tempo is 108 and the plan records beat unit 1.5 quarters, 72 per minute and the text "dotted quarter = 72".
2. **Given** a prompt with a quarter-note tempo ("120 bpm") or no tempo, **When** planned, **Then** the plan records no beat unit and its JSON is byte-identical to before.
3. **Given** a stored plan JSON without the beat-unit field, **When** it is loaded and composed, **Then** it plays as before (the missing field means the old route).

---

### User Story 3 - Export and re-import keep the elapsed time (Priority: P1)

The musician exports the jig to a MIDI file and opens it again; three bars still last 5 seconds.

**Why this priority**: AC-2.

**Independent Test**: Write the composed song to SMF, read it back, and compare the elapsed time of each of the first three bar lines: each is within one tick of the original.

**Acceptance Scenarios**:

1. **Given** the composed jig, **When** exported to SMF and re-imported, **Then** the bar lines of bars 2, 3 and 4 fall within one tick and 1 ms of the original elapsed time.
2. **Given** a planted re-import whose tempo was written as 72 quarters, **When** checked, **Then** the bar times differ by more than one tick per bar and the check rejects it.

### Edge Cases

- A half-note tempo ("half note = 70") gives 140 quarters; the plan keeps unit 2 quarters.
- A range with a beat unit ("dotted quarter = 60-66") keeps the midpoint as written per minute (63) and the unit.
- A tempo clamped to 40-200 keeps the stated unit and number; the plan tempo is the clamped value and the announcement says so (existing rule).
- A plan made by a model may carry the field; it is validated as in FR-003 when present.
- The historical Round1 tempo grammar reads no beat unit; nothing changes for it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: When the first stated tempo of a new brief (generate --prompt; a stored request or brief replayed plans as before, without the field) was written with a note value other than a quarter, the offline plan MUST record the beat unit in quarters, the number as written per minute and the written text.
- **FR-002**: The recorded beat unit MUST be written to the plan's saved form only when set, and read back unchanged; a saved plan without it MUST load and compose as before.
- **FR-003**: A recorded beat unit that disagrees with the plan tempo (more than 0.01 BPM from the written number times the unit, limited to 40-200 BPM) MUST be refused when a saved plan is loaded, with a typed error.
- **FR-004**: The composed song MUST run at the converted quarter tempo, so the elapsed time of N bars equals N bars at the converted tempo, within 1 ms, in the song's tempo map and the preview schedule.
- **FR-005**: An SMF export and re-import of that song MUST keep every bar line within one tick of the original position and within 1 ms of the original elapsed time.
- **FR-006a**: The checks run as a Qt-free core check; no CLI flag or MCP tool is added.
- **FR-006**: A check MUST reject the two planted faults: a song at the written number as quarters (AC-1 failing fixture) and a re-import off by more than one tick per bar (AC-2 failing fixture).
- **FR-007**: Nothing is sent; no provider is contacted. Tempo words are not touched (MG-1405).

### Key Entities

- **Tempo beat**: beat unit in quarters, number per minute as written, written text; part of an offline plan.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: For the 72 dotted-quarter jig, three bars last 5.000 s (±1 ms) in the song and the preview; the planted 72-quarter song (7.5 s) is rejected.
- **SC-002**: After export and re-import, 100% of the first three bar lines are within one tick and 1 ms; the planted re-import is rejected.
- **SC-003**: 100% of beat-unit forms of the MG-1408 list give a plan with the unit recorded; 0 quarter-note or tempo-free prompts change their plan JSON.

## Assumptions

- The beat unit is provenance only: the song, its MIDI bytes and the preview are those MG-1408 already produces.
- The standard MIDI file stores tempo per quarter note; the unit is kept in the plan and the announced tempo line, and the export keeps the elapsed time.
- No golden file changes: no golden plan is made from a beat-unit prompt (checked in research).
