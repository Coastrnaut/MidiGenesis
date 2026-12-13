# Feature Specification: MG-3538 The person chooses how many layers an AI song has

**Feature Branch**: `feat/b1000-ai-music-1` | **Created**: 2026-12-12 | **Status**: Draft

**Input**: the owner, 2026-12-12: "i want to be able to build large comprehesive multlayered songs for an album in ableton ... export like 20 layers for each midi file". The lead: the person chooses up to 32 layers; the default stays byte for byte as today.

## Background

- The song plan prompt names the tracks a song must have (bass, one harmony part, lead, drums) and no number, so the AI writes a small band. The sentence "Palette: 4 to 8 parts" stands in the album bible prompt, which no screen or command of the program sends; only a research tool does.
- A brief lists at most 16 instruments. The plan request of `studio song create` allows 4096 answer tokens, which is short for 32 tracks with section overrides.
- Codex (STEER.md of aaa632720, 2026-12-12 21:34): the plan check of `ai.cpp` refuses more than 16 tracks, the album palette stops at 16 parts, variants take at most 8 tracks, and the bass floor E1 excludes the low C, C sharp and D of drop tunings.
- Roles get name, role, engine, program, channel and range of every track (`tracks` of the song summary). They can tell two guitars apart when their names say what each does.

## Clarifications

### Session 2026-12-12 (autonomous defaults, reversible)

- Q: What is a layer? → A: One TRACK of the plan, drums and percussion included.
- Q: Which numbers? → A: 2 to 32. No number chosen = today's behaviour.
- Q: Where is the number kept? → A: In the song brief, as `layers`, written only when chosen. Stored briefs, drafts and their hashes stay as they are.
- Q: How does the prompt change? → A: A new text `plan.layers` version 1 is added after the unchanged plan prompt, only when a number is chosen.
- Q: Is a plan with another number of tracks refused? → A: No. The person sees "layers changed (24 to 20)" and decides. A refusal would waste a paid answer.
- Q: How does a DAW layout (MG-3539) fit? → A: Lane names go into the brief's instrument list, up to 32 of them when layers are chosen; the prompt asks for one track with exactly that name for each. No file of MG-3539 is needed or changed.
- Q: What if the connection allows fewer answer tokens than the plan may need? → A: The consented limit is never raised by the program. The person is told before anything is sent.
- Q: How does the bass floor follow the style? → A: The person chooses a tuning: `drop_d`, `drop_c_sharp` or `drop_c`. Nothing is guessed from words in the description. Without a choice the floor stays E1.
- Q: How do the checks know that a low note is meant? → A: Each tuning has a bass and a guitar (`drop_d_bass`, `drop_d_guitar`, and the same for `drop_c_sharp` and `drop_c`), whose range starts at the open lowest string. A plan that names one is a plan in that tuning; the song carries the id in the metadata key `mgl.low_tuned`. From then on every bass and guitar of the song is checked against that range, also with a PROGRAM of its own. The six names are left out of the general instrument list, because other programs choose from it and stored results would change.
- Q: The limit of 16 songs for an album, with a pool of 200 songs? → A: Stays. An album is the choice out of the pool, not the pool; its record must fit into one 16 KiB event, and several checks compare every pair of songs.
- Q: Variants? → A: The limit of 8 choices stays; all chosen tracks with the same group label are one choice, up to 32 tracks in all.
- Q: More than 15 pitched tracks? → A: The compile refuses them unless the plan has the line `CHANNELS REPEAT` (MG-3546). With more than 15 chosen layers the prompt asks for that line. MG-3540 (lane export) repeats channels in exported files only and does not change this limit.
- Q: Which places know the low tuning? → A: Plan check, lint, compile, the hard gate, the repair hint and "regenerate these bars". The other places that use an instrument range (plans of the built-in planner, evolution, mutation, register planning and the voice checkers) still use the standard range; that is MG-3547, low tuning everywhere.

## User Scenarios & Testing

### User Story 1 - A large song (Priority: P1)

**Independent Test**: the request built for 24 layers.

**Acceptance Scenarios**:

1. **Given** a brief with 24 layers, **When** the plan is requested, **Then** the prompt asks for 24 tracks, each with its own job and a name that says it, says that sections decide which layers play, that verses have fewer layers than choruses, and that only one low part holds long notes at a time.
2. **Given** a brief without a number, **When** the plan is requested, **Then** request, digest, stored brief and draft are the same bytes as before.
3. **Given** 24 chosen layers and a plan with 20 tracks, **When** the plan is shown, **Then** the review says that layers changed from 24 to 20.
4. **Given** 20 lane names in the brief, **When** the plan is requested, **Then** the prompt asks for one track with exactly each of these names.

### User Story 2 - Limits and cost before sending (Priority: P1)

**Independent Test**: the text shown for 24 layers with a small and a large connection limit.

**Acceptance Scenarios**:

1. **Given** 24 layers in the window, **When** the AI start step is shown, **Then** it names the answer tokens the plan may take, the connection's limit and the estimated cost, and warns when the limit is too small. Nothing was sent.
2. **Given** `studio song create --layers 24` as a dry run, **When** it ends, **Then** the result names the layers and the answer tokens, and no call was made.
3. **Given** 24 layers offline, **When** the built-in planner answers, **Then** the result says that it made fewer layers.

### User Story 3 - A plan that keeps its layers apart (Priority: P2)

**Independent Test**: planted plans with one fault each.

**Acceptance Scenarios**:

1. **Given** a verse with as many playing layers as the chorus, two held low parts at once, or two tracks named GUITAR_1 and GUITAR_2, **When** the plan is checked, **Then** one advisory names each fault. A plan without the fault gets none.

### User Story 4 - A song in a low tuning (Priority: P2)

**Independent Test**: a bass from C1 with and without the low tuned instrument.

**Acceptance Scenarios**:

1. **Given** the tuning "drop_c", **When** the plan is requested, **Then** the prompt allows the bass down to C1 and guitars down to C2 and names the two instruments to use.
2. **Given** a plan whose bass starts at C1 with `drop_c_bass`, **When** the plan and the finished song are checked, **Then** the range check accepts it; the same bass in a plan without a tuning, or with `drop_d_bass`, is reported.
3. **Given** a song in drop D, **When** the bars of its bass are made again, **Then** the new notes may go down to D1 and not below.
4. **Given** a plan in drop C without a bass, **When** the AI is asked to repair it, **Then** the hint names C1 and not E1.

### Edge Cases

- 1, 33 or a text as number: refused before anything is saved.
- More than 16 instruments without a chosen number: refused as before.
- A repair turn asks with the same number again, and so does the one continuation of a cut answer.
- More than 15 melodic tracks without the line `CHANNELS REPEAT`: refused, and the hint names the line.
- A brief read by an older program that does not know `layers`: refused there by name, as for every unknown field.

## Requirements

- **FR-001**: The song brief MUST hold an optional whole number `layers` from 2 to 32, written only when chosen; other values MUST be refused with the allowed range.
- **FR-002**: Without a number, the plan request, its digest, the stored brief and the stored draft MUST stay byte for byte the same.
- **FR-003**: With a number, the request MUST add the versioned text `plan.layers`, which MUST cover: the number, one job per track, names that say the job, entries per section, thinner verses, one held low part at a time, and lane names from the instrument list.
- **FR-004**: With a number, the brief MUST accept up to 32 instruments.
- **FR-005**: The answer limit used when the caller gives none MUST grow with the layers; the limit of a connection MUST NOT be raised by the program.
- **FR-006**: Before anything is sent the person MUST see the layers, the answer tokens the plan may take, the connection's limit, a warning when it is too small, and the cost estimate or why it is unknown.
- **FR-007**: The plan review MUST compare the chosen number with the number of tracks.
- **FR-008**: For plans with a chosen number the check MUST give advisories (never refusals) for: verses not thinner than choruses, more than one held low part in a section, and track names that differ only by a number.
- **FR-009**: The number MUST be reachable in `studio song create` and `song status` (`--layers`, or the brief file), in the MCP prompt `compose_with_midigenesis` (optional argument `layers`), and in the window (Brief tab and AI start step, kept equal).

- **FR-010**: The added text MUST ask for a few interacting voices first, spread over the layers by section, and MUST forbid reaching the number by copying notes.
- **FR-011**: The brief MUST hold an optional tuning (`drop_d`, `drop_c_sharp`, `drop_c`), reachable in the same places as the layers (`--tuning`, MCP argument `tuning`, Brief tab). With it the request MUST name the lowest notes of bass and guitar, and the range checks of plan and song MUST accept them in songs of that tuning only, down to its lowest string and not below. Without it all bytes and checks MUST stay as they are.
- **FR-012**: The plan check of `ai.cpp` and the album palette MUST accept 32 tracks or parts. Variants MUST count all chosen tracks of one group as one of their 8 choices.

## Success Criteria

- **SC-001**: 0 changed bytes in request, digest, brief and draft without a number.
- **SC-002**: For each of the numbers 2, 16 and 32 the request holds the number and an answer limit of at least 4096 tokens; 32 layers get more than 16.
- **SC-003**: Each of the three planted faults gives exactly its advisory; the sound plan gives none.
- **SC-004**: C1 is accepted in drop C and reported in drop C sharp, in drop D and without a tuning.

## Assumptions

- Evidence: `ai.song_layers` (tests/mgl/song_layers_check.cpp), `core.prompt_kit` (the new text's hash), `test_ai_song_flow`, `test_mcp_resources`, `test_structured`, the variant job check. Written and compiled, not run; runs are deferred to the final test run.
- No provider is called and nothing is spent by this work.
- The token numbers are our own estimate, not measured with a real model.
