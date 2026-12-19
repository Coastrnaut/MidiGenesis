# Feature Specification: MG-1487 Interlock reading anchored to a selected phrase

**Feature Branch**: `feat/g016-evaluation` (spec folder `1487-mg-1487-evaluation-metric-catalog-and-calibration-musician-interact`)

**Created**: 2026-12-19

**Status**: Draft

**Input**: Ledger acceptance of MG-1487 (AC-1): "The interlock reading can be anchored to a selected phrase: it names the busiest part within that phrase and reports how much the others fill its gaps there. Test core.metric.interlock_selected_phrase [fail: The busiest part is always taken over the whole song.]"

## Clarifications

### Session 2026-12-19

Autonomous run (lead brief: no blocking questions); each answer is the recommended default, recorded as a reversible decision.

- Q: Which slots make up the phrase's grid? → A: Every sixteenth slot of every selected bar (each bar's meter), after the selection is clipped to the song's last bar.
- Q: What is the song's last bar for a selection? → A: The bar holding the end of the song's last note (last tick it sounds); a selection starting after it is refused, one running past it is clipped there.
- Q: When does the phrase reading equal the whole-song reading? → A: When bars 1 through the bar of the song's last onset are selected, because the whole-song reading counts the slots of exactly those bars.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Read the interlock of one phrase (Priority: P1)

As a musician I want to select a phrase (a range of bars) and see which part is busiest there and how much the other parts fill its gaps there, so I can judge the interlock of that passage rather than of the whole song.

**Why this priority**: This is the acceptance; the named failure is taking the busiest part over the whole song.

**Independent Test**: A planted song where the drums are busiest over the whole song but the guitar is busiest in bars 5-8: selecting bars 5-8 names the guitar and gives the fill share computed only from those bars.

**Acceptance Scenarios**:

1. **Given** a song and a selected phrase, **When** the interlock reading is anchored to it, **Then** it names the part with the most occupied sixteenth slots within the phrase, gives that part's occupied slots, the phrase's slots, the gaps the others fill there and the fill share.
2. **Given** the same song with bars 1 through the bar of its last onset selected, **When** the reading runs, **Then** its fill share equals the registered whole-song interlock reading (`groove.complementary_coverage`) for that song exactly, and its busiest part is the whole-song busiest part.
3. **Given** a phrase where one other part fills more gaps than another, **When** the reading runs, **Then** each other part is listed with the number of the busiest part's gaps it fills in the phrase.

---

### User Story 2 - Clear answers when the phrase cannot be read (Priority: P2)

As a musician I want a plain reason instead of a number when the selected phrase cannot be read.

**Acceptance Scenarios**:

1. **Given** a phrase with fewer than two parts sounding in it, **When** the reading runs, **Then** it is unknown with the reason "fewer than two parts with notes in the phrase".
2. **Given** a phrase where the busiest part occupies every slot, **When** the reading runs, **Then** it is unknown with the reason "the busiest part occupies every grid slot of the phrase".
3. **Given** a selection outside the song or of no bars, **When** the reading is asked for, **Then** it is refused with a named error and nothing else happens.

### Edge Cases

- Notes are counted by their onset: a note that starts before the phrase and sounds into it does not occupy a slot of the phrase.
- Ties for the busiest part go to the earlier part in track order.
- Several notes of one part on the same slot occupy it once.
- Zero-length notes are ignored, as in the whole-song reading.
- Swing and the meter map follow the whole-song reading's sixteenth grid (the song's declared swing, each bar's meter).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The reading takes a song and a selected phrase given as a first bar and a bar count (bars counted from 1 for the person; the phrase covers whole bars).
- **FR-002**: Within the phrase it uses the same sixteenth grid and the same definition of parts (tracks with notes of positive length) as the whole-song interlock reading; only parts with an onset in the phrase count.
- **FR-003**: The busiest part is the part with the most occupied slots among onsets inside the phrase (ties: earlier track); the reading names it.
- **FR-004**: The fill share is (slots occupied by any part in the phrase - slots of the busiest part) / (slots of the phrase - slots of the busiest part), with each count and the share reported.
- **FR-005**: For each other part, the reading reports how many of the busiest part's empty slots in the phrase it fills.
- **FR-006**: Unknown readings carry the reasons of User Story 2; an invalid selection is refused with `interlock.bad_phrase` (first bar below 1, bar count below 1, no notes in the song, or a first bar after the song's last bar). A selection running past the song's last bar is clipped there and the reading reports the bars it read.
- **FR-007**: The reading also names the whole-song busiest part beside the phrase's, so the person sees when they differ.
- **FR-008**: The reading has a plain-text form: one line with the phrase, the busiest part and the share, then one line per other part.
- **FR-009**: The reading is read-only and deterministic. The registered metric `groove.complementary_coverage`, its value for every song and the locked CHART are unchanged.

### Key Entities

- **Phrase selection**: first bar (1-based), bar count.
- **Phrase interlock reading**: phrase; busiest part and its slots; phrase slots; union slots; fill share or unknown with reason; whole-song busiest part; per-part fills.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted song the phrase reading names the guitar while the whole-song busiest part is the drums (the named failure cannot pass).
- **SC-002**: With bars 1 through the bar of the song's last onset selected, the fill share equals the registered `groove.complementary_coverage` value exactly.
- **SC-003**: The test `core.metric.interlock_selected_phrase` passes.
- **SC-004**: No existing test, golden or metric value changes.

## Assumptions

- "Interlock reading" is the registered complementary-coverage descriptor of the groove family (MG-264); its whole-song form stays as it is.
- Delivery is a Qt-free core reading with its test, as MG-1471; no CLI, MCP or studio surface is added in this feature.
